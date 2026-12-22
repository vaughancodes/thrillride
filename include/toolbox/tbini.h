// Toolbox private-profile (INI) helpers. Default file: <exe>.INI next to the exe or in the
// current directory, else <InstallPath>\<app>.INI from %WINDIR%\SIERRA.INI.
#ifndef TOOLBOX_TBINI_H
#define TOOLBOX_TBINI_H

void TBIniInit();                                                              // 0x441b50
char* __fastcall TBIniRead(const char* section, const char* key, const char* def,
                           const char* file);                                  // 0x441c70
int __fastcall TBIniWrite(const char* section, const char* key, const char* value,
                           const char* file);                                  // 0x441d50

extern char g_tbIniFile[300];     // 0x48c840
extern char g_tbIniSection[300];  // 0x48d96c (exe base name)

#endif
