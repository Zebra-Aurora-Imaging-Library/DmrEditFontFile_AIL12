///////////////////////////////////////////////////////////////////////////////
// Aurora Imaging Library
// Filename:    DmrEditFontFile.cpp
//
// Description: This program helps the user to edit a Dot Matrix Reader (SureDotOCR®) font.
//              The user can also add new characters to the font.
//
// © 1992-2026 Zebra Technologies Corp. and/or its affiliates
// All Rights Reserved
///////////////////////////////////////////////////////////////////////////////

#include <AIL.h>
#include "../../DmrUtil/C++/FontUtil.h"
#include "../../DmrUtil/C++/CharacterCreator.h"
#include "../../DmrUtil/C++/VisualizeFont.h"

#if M_AIL_USE_WINDOWS
#include <tchar.h>
#endif
//****************************************************************************
// Constants.
//****************************************************************************

// Maximum length of the string to read.
static const AIL_INT STRING_LENGTH_MAX = 255;

//****************************************************************************
// Example description.
//****************************************************************************
void PrintHeader()
   {
   MosPrintf(AIL_TEXT("[EXAMPLE NAME]\n")
             AIL_TEXT("DmrEditFontFile\n\n")
             AIL_TEXT("[SYNOPSIS]\n")
             AIL_TEXT("This program helps edit a Dot Matrix Reader (SureDotOCR) font (.mdmrf).\n")
             AIL_TEXT("The user can modify a character or add a new character to\n")
             AIL_TEXT("the font file interactively.\n\n"));

   MosPrintf(AIL_TEXT("Note that predefined font files can be found in\n")
             AIL_TEXT("your \\Aurora Imaging Library\\##\\Contexts installation directory.\n\n"));
   }

int MosMain()
   {
   PrintHeader();

   AIL_ID   AilApplication,           // Application identifier.
            AilSystem;                // System identifier.     

   AIL_TEXT_CHAR UserCharName[STRING_LENGTH_MAX] = AIL_TEXT("");

   // Allocate the application.
   MappAlloc(M_NULL, M_DEFAULT, &AilApplication);

   // Alloc the system
   MsysAlloc(M_DEFAULT, M_SYSTEM_HOST, M_DEFAULT, M_DEFAULT, &AilSystem);

   // Allocate a dmr context to stream the font.
   AIL_ID AilDmrContext = MdmrAlloc(AilSystem, M_DOT_MATRIX, M_DEFAULT, M_NULL);

   // Ask User to press any key to create a font file or to press 'e' to exit.
   AIL_TEXT_CHAR MyChar = ' ';

   while(MyChar != 'e' || MyChar != 'E')
      {
      MosPrintf(AIL_TEXT("Press 'E' to exit or press any other key to edit a font.\n\n"));

      // Get the last character.
      MyChar = (AIL_TEXT_CHAR)MosGetch();

      if (MyChar == 'e' || MyChar == 'E')
         break;

      // Import a font interactively.
      MappControl(M_ERROR, M_PRINT_DISABLE);
      MdmrImportFont(M_INTERACTIVE, M_DMR_FONT_FILE, AilDmrContext, M_NEW_LABEL,
                     M_IMPORT_ALL_CHARS, M_DEFAULT);
      MappControl(M_ERROR, M_PRINT_ENABLE);

      if (MdmrInquire(AilDmrContext, M_NUMBER_OF_FONTS, M_NULL) == 0)
         {
         MosPrintf(AIL_TEXT("File opening failed.\n"));
         MosPrintf(AIL_TEXT("Please check the context and make sure you have a Full license.\n\n"));
         continue;
         }

      // Get the font size of the application.
      AIL_INT FontSizeX = MdmrInquireFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT,
                                          M_NULL, M_FONT_SIZE_COLUMNS, M_NULL);
      AIL_INT FontSizeY = MdmrInquireFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT,
                                          M_NULL, M_FONT_SIZE_ROWS, M_NULL);

      // Create the character creator class that will be used to generate characters.
      CCharCreator* pCharCreator = new CCharCreator(AilSystem, FontSizeX, FontSizeY);

      bool AddCharacter = true;
      while(AddCharacter)
         {
         // Display all the character font in a single display.
         CVisualizeFont DisplayFont(AilSystem, AilDmrContext);
         DisplayFont.VisualizeFont();

         // Ask if the user wants to edit another character/characters.
         MosPrintf(AIL_TEXT("Press 'D' to edit a character or press any ")
                     AIL_TEXT("other key to continue.\n\n"));

         // Get the last character.
         MyChar = (AIL_TEXT_CHAR)MosGetch();

         if (MyChar != AIL_TEXT('d') && MyChar != AIL_TEXT('D'))
            {
            AddCharacter = false;
            break;
            }

         // Ask the user to type a character to edit.
         MosPrintf(AIL_TEXT("Type a character value to edit then press any key: "));
#if M_AIL_USE_LINUX
         fgets(UserCharName, STRING_LENGTH_MAX, stdin);
         UserCharName[strcspn(UserCharName, AIL_TEXT("\n"))] = AIL_TEXT('\0');
#else
         _fgetts(UserCharName, _countof(UserCharName), stdin);
         UserCharName[_tcscspn(UserCharName, AIL_TEXT("\n"))] = AIL_TEXT('\0');
#endif
         MosPrintf(AIL_TEXT("\n"));

         // Find the character in the existing font.
         MappControl(M_ERROR, M_PRINT_DISABLE);
         AIL_INT CharIndex = MdmrInquireFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT,
                                             UserCharName, M_CHAR_INDEX_VALUE, M_NULL);
         AIL_INT InquireFontError = MappGetError(M_DEFAULT, M_CURRENT, M_NULL);
         MappControl(M_ERROR, M_PRINT_ENABLE);

         // If the character name was valid.
         if (InquireFontError == M_NULL_ERROR)
            {
            bool NewChar = CharIndex == M_INVALID;
            vector<AIL_UINT8> DotChar(FontSizeX * FontSizeY, 0xFF);
            if (NewChar)
               MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, UserCharName,
                               M_CHAR_ADD, M_DEFAULT, &DotChar[0]);
            else
               {
               // Get the character matrix and load it in the character creator.
               MdmrInquireFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, UserCharName,
                               M_CHAR_TEMPLATE + M_TYPE_AIL_UINT8, &DotChar[0]);
               pCharCreator->LoadCharacter(DotChar);
               }

            // Get the char name and the hexadecimal char name.
            mstring CharName;
            FontUtil::GetCharName(AilDmrContext, UserCharName, M_NULL, &CharName);
            mstring CharHexName;
            FontUtil::GetCharName(AilDmrContext, UserCharName, M_HEX_UTF16_FOR_ALL, &CharHexName);

            // Create the character. Add it if not empty.
            if (pCharCreator->CreateCharacterInteractive(CharName.c_str(), CharHexName.c_str(), NewChar))
               {
               // Put the modified character in the font.
               MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, UserCharName,
                               M_CHAR_TEMPLATE, M_DEFAULT, &(pCharCreator->DotCharMatrix())[0]);
               }
            else if (NewChar)
               {
               // Remove the character from the font if it is new.
               MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, CharName.c_str(),
                               M_CHAR_DELETE, M_DEFAULT, M_NULL);
               MosPrintf(AIL_TEXT("Unable to add new character because it was empty.\n\n"));
               }
            else
               MosPrintf(AIL_TEXT("Unable to replace character because the new character was empty.\n\n"));

            }
         else
            MosPrintf(AIL_TEXT("Unable to edit the supplied character. The character may ")
                      AIL_TEXT("be invalid.\n\n"));
         }
      delete pCharCreator;

      // Export the font.
      FontUtil::ExportFont(AilDmrContext, 0);

      // Remove the font.
      MdmrControl(AilDmrContext, M_FONT_DELETE, M_FONT_INDEX(0));
      }

   // Free the dmr context.
   MdmrFree(AilDmrContext);

   // Free system and application.
   MsysFree(AilSystem);
   MappFree(AilApplication);

   return 0;
   }
