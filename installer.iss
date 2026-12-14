; Inno Setup installer for Student Grades (SD1) 1.0
[Setup]
AppName=Student Grades (SD1)
AppVersion=1.0
AppPublisher=VVK
AppPublisherURL=https://github.com/nassimkachkach/student-grades
AppCopyright=Copyright (c) Nassim Kachkach
AppId={{B73A5E32-0D32-4A74-A9B1-6A7D8A2CD50A}
DefaultDirName={autopf}\VVK\Nassim_Kachkach
DefaultGroupName=VVK\Nassim Kachkach\Student Grades
OutputDir=installer
OutputBaseFilename=SD1-Student-Grades-Setup-1.0
SetupIconFile=
Compression=lzma
SolidCompression=yes
PrivilegesRequired=lowest

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:";

[Files]
Source: "build\SD1-Student-Grades.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "Readme.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Student Grades (SD1)"; Filename: "{app}\SD1-Student-Grades.exe"
Name: "{group}\Uninstall Student Grades (SD1)"; Filename: "{uninstallexe}"
Name: "{commondesktop}\Student Grades (SD1)"; Filename: "{app}\SD1-Student-Grades.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\SD1-Student-Grades.exe"; Description: "Launch Student Grades (SD1)"; Flags: nowait postinstall skipifsilent
