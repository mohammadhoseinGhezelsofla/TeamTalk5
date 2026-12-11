; Inno Setup script for standalone TeamTalk 5 Classic installer

#ifndef BaseDir
  #define BaseDir "C:\tt5dist\TeamTalk5_x64\TeamTalk5"
#endif

#ifndef InstallDir
  #define InstallDir BaseDir + "\Build\install\x64"
#endif

#define GetAppVersion GetVersionNumbersString(InstallDir + "\Client\TeamTalkClassic\TeamTalk5Classic.exe")

[Setup]
AppName=TeamTalk5 Classic
AppVersion={#GetAppVersion}
VersionInfoVersion={#GetAppVersion}
AppVerName=TeamTalk 5 Classic
AppPublisher=BearWare.dk
AppPublisherURL=http://www.bearware.dk
AppSupportURL=http://www.bearware.dk
AppUpdatesURL=http://www.bearware.dk
DefaultDirName={autopf}\TeamTalk5Classic
DefaultGroupName=TeamTalk 5 Classic
AllowNoIcons=yes
OutputBaseFilename=TeamTalk_v{#GetAppVersion}_Classic_Setup
SetupIconFile={#BaseDir}\Client\TeamTalkClassic\res\TeamTalk.ico
Compression=lzma2/ultra64
SolidCompression=yes
LicenseFile=License.txt
ArchitecturesInstallIn64BitMode=x64compatible

[Types]
Name: "i_classic"; Description: "{cm:Classic}"
Name: "i_classic_full"; Description: "{cm:ClassicFull}"

[Components]
Name: "classic"; Description: "Classic Client files"; Types: i_classic i_classic_full; Flags: fixed
Name: "server"; Description: "Server files"; Types: i_classic_full

[Languages]
Name: ar; MessagesFile: "compiler:Languages\Arabic.isl"
Name: bg; MessagesFile: "compiler:Languages\Bulgarian.isl"
Name: ca; MessagesFile: "compiler:Languages\Catalan.isl"
Name: co; MessagesFile: "compiler:Languages\Corsican.isl"
Name: cs; MessagesFile: "compiler:Languages\Czech.isl"
Name: da; MessagesFile: "compiler:Languages\Danish.isl"
Name: de; MessagesFile: "compiler:Languages\German.isl"
Name: en; MessagesFile: "compiler:Default.isl"
Name: es; MessagesFile: "compiler:Languages\Spanish.isl"
Name: fa; MessagesFile: "Languages\Persian.isl"
Name: fi; MessagesFile: "compiler:Languages\Finnish.isl"
Name: fr; MessagesFile: "compiler:Languages\French.isl"
Name: he; MessagesFile: "compiler:Languages\Hebrew.isl"
Name: hu; MessagesFile: "compiler:Languages\Hungarian.isl"
Name: hy; MessagesFile: "compiler:Languages\Armenian.isl"
Name: it; MessagesFile: "compiler:Languages\Italian.isl"
Name: ja; MessagesFile: "compiler:Languages\Japanese.isl"
Name: ko; MessagesFile: "compiler:Languages\Korean.isl"
Name: nl; MessagesFile: "compiler:Languages\Dutch.isl"
Name: no; MessagesFile: "compiler:Languages\Norwegian.isl"
Name: pl; MessagesFile: "compiler:Languages\Polish.isl"
Name: pt_BR; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: pt_PT; MessagesFile: "compiler:Languages\Portuguese.isl"
Name: ru; MessagesFile: "compiler:Languages\Russian.isl"
Name: sk; MessagesFile: "compiler:Languages\Slovak.isl"
Name: sl; MessagesFile: "compiler:Languages\Slovenian.isl"
Name: sv; MessagesFile: "compiler:Languages\Swedish.isl"
Name: ta; MessagesFile: "compiler:Languages\Tamil.isl"
Name: tr; MessagesFile: "compiler:Languages\Turkish.isl"
Name: uk; MessagesFile: "compiler:Languages\Ukrainian.isl"
Name: "zh_CN"; MessagesFile: "Languages\ChineseSimplified.isl"

[Messages]
BeveledLabel={cm:LanguageName}

[CustomMessages]
en.Classic=TeamTalk 5 Classic Client for Accessibility
en.ClassicFull=TeamTalk 5 Classic Client for Accessibility & Server
fa.Classic=برنامۀ تیم‌تاک5 کلاسیک (ویژۀ دسترسی‌پذیری)
fa.ClassicFull=برنامۀ تیم‌تاک5 کلاسیک همراه با سِروِر
fr.Classic=Client TeamTalk 5 Classic pour l'accessibilité
fr.ClassicFull=Client TeamTalk 5 Classic et Serveur
ko.Classic=TeamTalk 5 클래식 클라이언트 (접근성용)
ko.ClassicFull=TeamTalk 5 클래식 클라이언트 및 서버
zh_CN.Classic=TeamTalk 5 经典客户端（无障碍版）
zh_CN.ClassicFull=TeamTalk 5 经典客户端 & 服务器

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "quicklaunchicon"; Description: "{cm:CreateQuickLaunchIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
;x64
Source: "{#InstallDir}\Client\TeamTalkClassic\TeamTalk5Classic.exe"; DestDir: "{app}"; Components: classic; Flags: ignoreversion; Check: Is64BitInstallMode;
Source: "{#InstallDir}\Library\TeamTalk_DLL\TeamTalk5.dll"; DestDir: "{app}"; Components: classic; Flags: ignoreversion; Check: Is64BitInstallMode;
Source: "{#InstallDir}\Server\tt5svc.exe"; DestDir: "{app}"; Components: server; Flags: ignoreversion; Check: Is64BitInstallMode;
Source: "{#InstallDir}\Server\tt5srv.exe"; DestDir: "{app}"; Components: server; Flags: ignoreversion; Check: Is64BitInstallMode;

;server scripts
Source: "{#BaseDir}\Setup\Server\Windows\tt5svc_install.bat"; DestDir: "{app}"; Components: server; Flags: ignoreversion;
Source: "{#BaseDir}\Setup\Server\Windows\tt5svc_uninstall.bat"; DestDir: "{app}"; Components: server; Flags: ignoreversion;
Source: "{#BaseDir}\Setup\Server\Windows\tt5srv_console.bat"; DestDir: "{app}"; Components: server; Flags: ignoreversion;

;license and help
Source: "License.txt"; DestDir: "{app}"; Components: classic; Flags: ignoreversion;
Source: "{#BaseDir}\Documentation\TeamTalk\output\TeamTalk5.chm"; DestDir: "{app}"; Components: classic; Flags: ignoreversion skipifsourcedoesntexist;

;wave files
Source: "{#BaseDir}\Setup\Client\Sounds\Majorly-G\*"; DestDir: "{app}\Sounds\Majorly-G"; Components: classic; Flags: ignoreversion;
Source: "{#BaseDir}\Setup\Client\Sounds\Old\*"; DestDir: "{app}\Sounds\Old"; Components: classic; Flags: ignoreversion;
Source: "{#BaseDir}\Setup\Client\Sounds\*.wav"; DestDir: "{app}\Sounds"; Components: classic; Flags: ignoreversion;

;classic language files
Source: "{#BaseDir}\Client\TeamTalkClassic\lng_classic\*.lng"; DestDir: "{app}\lng_classic"; Components: classic; Flags: ignoreversion;

[Icons]
Name: "{group}\TeamTalk 5 Classic"; Filename: "{app}\TeamTalk5Classic.exe"; WorkingDir: "{app}"; Components: classic;
Name: "{commondesktop}\TeamTalk 5 Classic"; Filename: "{app}\TeamTalk5Classic.exe"; WorkingDir: "{app}"; Components: classic; Tasks: desktopicon;
Name: "{group}\TeamTalk 5 Help"; Filename: "{app}\TeamTalk5.chm"; WorkingDir: "{app}"; Check: FileExists(ExpandConstant('{app}\TeamTalk5.chm'));
Name: "{userappdata}\Microsoft\Internet Explorer\Quick Launch\TeamTalk Classic"; Filename: "{app}\TeamTalk5Classic.exe"; WorkingDir: "{app}"; Components: classic; Tasks: quicklaunchicon;
Name: "{group}\TeamTalk 5 NT Service\Install TeamTalk NT Service"; Filename: "{app}\tt5svc_install.bat"; WorkingDir: "{app}"; Components: server;
Name: "{group}\TeamTalk 5 NT Service\Uninstall TeamTalk NT Service"; Filename: "{app}\tt5svc_uninstall.bat"; WorkingDir: "{app}"; Components: server;
Name: "{group}\TeamTalk 5 Console Server"; Filename: "{app}\tt5srv_console.bat"; WorkingDir: "{app}"; Components: server;

[Run]
Filename: "{app}\TeamTalk5Classic.exe"; Description: "{cm:LaunchProgram,TeamTalk Classic}"; WorkingDir: "{app}"; Parameters: ""; Components: classic; Flags: postinstall nowait skipifsilent

[Registry]
Root: HKCR; Subkey: "TeamTalk"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk"; ValueType: string; ValueData: "TeamTalk Host Settings"; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk\DefaultIcon"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk\DefaultIcon"; ValueType: string; ValueData: """{app}\TeamTalk5Classic.exe"""; Components: classic; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk\Shell"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk\Shell"; ValueType: string; ValueData: "Open"; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk\Shell\Open"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk\Shell\Open"; ValueType: string; ValueData: ""; Flags: uninsdeletekey
Root: HKCR; Subkey: "TeamTalk\Shell\Open\Command"; ValueType: string; ValueData: """{app}\TeamTalk5Classic.exe"" ""%1"""; Components: classic; Flags: uninsdeletekey

Root: HKCR; Subkey: "tt"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt"; ValueType: string; ValueData: "URL:TeamTalk Protocol"; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt"; ValueType: string; ValueName: "URL Protocol"; ValueData: ""; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt\DefaultIcon"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt\DefaultIcon"; ValueType: string; ValueData: """{app}\TeamTalk5Classic.exe"""; Components: classic; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt\Shell"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt\Shell"; ValueType: string; ValueData: "Open"; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt\Shell\Open"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt\Shell\Open"; ValueType: string; ValueData: ""; Flags: uninsdeletekey
Root: HKCR; Subkey: "tt\Shell\Open\Command"; ValueType: string; ValueData: """{app}\TeamTalk5Classic.exe"" ""%1"""; Components: classic; Flags: uninsdeletekey

Root: HKCR; Subkey: ".tt"; ValueType: none; Flags: uninsdeletekey
Root: HKCR; Subkey: ".tt"; ValueType: string; ValueData: "TeamTalk"; Flags: uninsdeletekey

Root: HKCR; Subkey: "TeamTalk\DefaultIcon"; ValueType: none; ValueName: "InstallPath"; ValueData: "{app}"

[InstallDelete]
; Delete Tolk DLLs from previous installations
Type: files; Name: "{app}\Tolk.dll"
Type: files; Name: "{app}\nvdaControllerClient64.dll"
Type: files; Name: "{app}\SAAPI64.dll"
; Delete OpenSSL DLLs from previous installations (no longer deployed)
Type: files; Name: "{app}\libcrypto-3-x64.dll"
Type: files; Name: "{app}\libssl-3-x64.dll"
