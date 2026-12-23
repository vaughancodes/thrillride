// Toolbox private-profile (INI) helpers. Default file: <exe>.INI next to the exe or in the
// current directory, else <InstallPath>\<app>.INI from %WINDIR%\SIERRA.INI.
#ifndef TOOLBOX_TBINI_H
#define TOOLBOX_TBINI_H

void TBIniInit();
char* __fastcall TBIniRead(const char* section, const char* key, const char* def,
                           const char* file);
int __fastcall TBIniWrite(const char* section, const char* key, const char* value,
                           const char* file);

extern char g_tbIniFile[300];
extern char g_tbIniSection[300];  // exe base name

#endif
