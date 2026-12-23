# Walkthrough: prepare your Windows PC for The Day Is Here

Follow this walkthrough on each person's Windows PC. Start by collecting the
PC's information, then install the development tools on whichever PC or PCs will
build the game. You do not need to choose the build PC before collecting the report.

The PC used to edit and build the project needs Unreal Engine and Visual Studio.
A PC used only to test a packaged build does not need either tool. The packaged
build will include instructions for its runtime prerequisites when available.

## Step 1: decide what you want this PC to do

Choose one of these roles for now:

- **Develop and build:** you want to edit the game or produce the Windows build.
  Complete every step below.
- **Playtest only:** you want to run the build your friend shares with you.
  Complete Step 2 and share the report. You can stop there until a packaged build
  is ready; you do not need to download the development tools.
- **Undecided:** complete Step 2 first. Share the report so we can help choose.

**Before continuing:** if this is a development PC, plan for **200 GB of free SSD
space** for the initial tools, project, caches, and packaged builds. This is our
working allowance, not an exact installer size.

## Step 2: collect your Windows and hardware information

Open **PowerShell** from the Start menu. Administrator access is not required for
this report. Copy and paste the entire block below. It prints the report and saves
`the-day-is-here-windows-info.txt` in your user folder.

```powershell
$reportPath = Join-Path $env:USERPROFILE 'the-day-is-here-windows-info.txt'
$report = & {
    '=== Windows ==='
    Get-CimInstance Win32_OperatingSystem |
        Select-Object Caption, Version, BuildNumber, OSArchitecture |
        Format-List | Out-String

    '=== CPU ==='
    Get-CimInstance Win32_Processor |
        Select-Object Name, NumberOfCores, NumberOfLogicalProcessors |
        Format-List | Out-String

    '=== Memory ==='
    Get-CimInstance Win32_ComputerSystem |
        Select-Object @{Name='RAM_GB';Expression={
            [math]::Round($_.TotalPhysicalMemory / 1GB, 1)
        }} | Format-List | Out-String

    '=== Graphics cards ==='
    Get-CimInstance Win32_VideoController |
        Select-Object Name, DriverVersion, DriverDate |
        Format-List | Out-String

    '=== Drive space ==='
    Get-Volume | Where-Object DriveLetter |
        Select-Object DriveLetter, DriveType,
            @{Name='Size_GB';Expression={[math]::Round($_.Size / 1GB, 1)}},
            @{Name='Free_GB';Expression={[math]::Round($_.SizeRemaining / 1GB, 1)}} |
        Format-Table -AutoSize | Out-String

    '=== Physical storage ==='
    Get-PhysicalDisk |
        Select-Object FriendlyName, MediaType, BusType,
            @{Name='Size_GB';Expression={[math]::Round($_.Size / 1GB, 1)}} |
        Format-Table -AutoSize | Out-String

    '=== Visual Studio installations ==='
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        & $vswhere -products '*' -format json
        '=== Visual Studio installations with C++ build tools ==='
        & $vswhere -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        '=== Installed MSVC toolset folders ==='
        & $vswhere -products '*' -property installationPath | ForEach-Object {
            $toolsPath = Join-Path $_ 'VC\Tools\MSVC'
            if (Test-Path $toolsPath) {
                Get-ChildItem $toolsPath -Directory |
                    Select-Object Name, @{Name='Has_x64_Compiler';Expression={
                        Test-Path (Join-Path $_.FullName 'bin\Hostx64\x64\cl.exe')
                    }} |
                    Format-Table -AutoSize | Out-String
            }
        }
    } else {
        'Visual Studio Installer was not found in its usual location.'
    }

    '=== Installed Windows SDK folders ==='
    $sdkPath = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\Include'
    if (Test-Path $sdkPath) {
        Get-ChildItem $sdkPath -Directory | Select-Object Name |
            Format-Table -AutoSize | Out-String
    } else {
        'Windows SDK headers were not found in their usual location.'
    }

    '=== .NET SDKs (C# build tooling) ==='
    if (Get-Command dotnet -ErrorAction SilentlyContinue) {
        dotnet --list-sdks
        dotnet --list-runtimes
    } else {
        'dotnet was not found on PATH.'
    }

    '=== Git and Git LFS ==='
    if (Get-Command git -ErrorAction SilentlyContinue) {
        git --version
        git lfs version
    } else {
        'Git was not found on PATH.'
    }

    '=== Programming language and build commands on PATH ==='
    $commands = 'cl.exe', 'clang.exe', 'gcc.exe', 'cmake.exe', 'ninja.exe',
        'dotnet.exe', 'py.exe', 'python.exe', 'node.exe', 'npm.cmd',
        'rustc.exe', 'cargo.exe', 'go.exe', 'java.exe', 'javac.exe'
    foreach ($commandName in $commands) {
        $found = Get-Command $commandName -CommandType Application -ErrorAction SilentlyContinue
        if ($found) {
            $found | Select-Object Name, Source | Format-Table -AutoSize | Out-String
        } else {
            "$commandName : not found on PATH"
        }
    }

    '=== Package manager ==='
    if (Get-Command winget -ErrorAction SilentlyContinue) {
        winget --version
    } else {
        'winget was not found; use the manual installer instructions below.'
    }
}
$report | Out-File -FilePath $reportPath -Encoding utf8
$report
Write-Host "Report saved to: $reportPath"
```

**Check your result:** PowerShell should print the sections above and finish with
`Report saved to: ...`. Open File Explorer, paste `%USERPROFILE%` into its address
bar, and open `the-day-is-here-windows-info.txt` to confirm the report exists.

Share the report with the person helping set up the project. Also tell them:

- Which PC you want to use to build the game, or whether that is undecided.
- The graphics card's dedicated VRAM amount: **Task Manager → Performance → GPU**.
  The report does not attempt to infer VRAM from Windows' unreliable `AdapterRAM` field.
- Whether the intended installation drive is an SSD. Some storage drivers report
  an unspecified media type in the report.
- Any Unreal Engine versions already installed, and their installation folders.
  Check the Epic Games Launcher for the version and installation details.
- Whether you can install software with administrator approval.

Review the report before sharing: Visual Studio's installer information can
include local installation paths. It does not intentionally collect passwords,
product keys, serial numbers, or account credentials.

**If a command reports an error:** keep the output and share the error with the
report. Missing tools are useful information; you do not need to install them
just to complete this step.

**Next:** if this PC will develop/build the game, continue. If it is only for
playtesting or you are undecided, you can stop here and send the report first.

## Step 3: read the tool checks and install what is missing

Look through the report before installing anything:

- **C++ compiler:** the Visual Studio section should list an MSVC toolset folder
  beginning with `14.44` and `Has_x64_Compiler` should be `True`. If either is
  missing, follow Step 4 to install or modify Visual Studio.
- **`cl.exe` not found on PATH:** this is normal in ordinary PowerShell, even with
  Visual Studio installed. The MSVC folder check above is more useful here.
  To inspect the actual compiler, open **x64 Native Tools Command Prompt for
  VS 2022** from Start and run `cl`. It prints the compiler version and may then
  report that no source file was supplied; that is expected for this check.
- **.NET/C#:** `dotnet --list-sdks` lists installed SDKs. An empty SDK list means
  the command is installed but no system SDK is available. Report what you see;
  use Unreal's supplied build tooling first rather than installing unrelated SDK
  versions. If a build specifically requests .NET 8, use the
  [Microsoft .NET 8 download page](https://dotnet.microsoft.com/en-us/download/dotnet/8.0)
  and choose **SDK → Windows → x64** for an Intel/AMD PC. An SDK includes the
  compiler; installing only a runtime is insufficient for development.
- **Git:** if missing, install it with the command below or the
  [official Git for Windows installer](https://git-scm.com/downloads/win).
- **Git LFS:** `git lfs version` should print a version. If Git reports that `lfs`
  is not a command, install it from [Git LFS](https://git-lfs.com/), reopen
  PowerShell, and run the checks again.

To install Git using PowerShell:

```powershell
winget install --id Git.Git --exact --source winget
```

Close and reopen PowerShell after installation, then check:

```powershell
git --version
git lfs version
```

Once both work, enable Git LFS for your Windows user account:

```powershell
git lfs install
```

**Other languages are an inventory, not a prerequisite list.** This Unreal C++
project does not currently require separate Python, Node.js, Rust, Go, Java,
GCC, Clang, CMake, or Ninja installations. Their absence does not block setup.
A reported path shows that a command is discoverable, not that the installation
works. In particular, `python.exe` under `WindowsApps` can be a Microsoft Store
alias rather than an installed Python interpreter.

If you later need one of those languages for a separate task, use its official
installer instructions:

- [Python for Windows](https://www.python.org/downloads/windows/)
- [Node.js](https://nodejs.org/en/download)
- [Rust](https://www.rust-lang.org/tools/install)
- [Go](https://go.dev/doc/install)
- [Microsoft OpenJDK for Java](https://learn.microsoft.com/en-us/java/openjdk/download)
- [CMake](https://cmake.org/download/)

**Next:** use the following baseline for the Unreal development tools.

### Versions for the first playable

- **Unreal Engine: 5.7.4**, the released hotfix, installed through Epic Games Launcher.
- **Visual Studio Community 2022: 17.14**, with the latest available 17.14 servicing update.
- **MSVC v143: 14.44 toolset family**. Epic lists compiler version 14.44.35214
  for UE 5.7; installed toolset folder and compiler version numbers may differ.
- **Windows SDK: 10.0.22621.0**, selected explicitly below.

These are the proposed project baseline; the Windows build has not yet been
validated. Use these versions together before changing the engine/toolchain.
Epic recommends VS 2022 17.14 for UE 5.7 in its
[Visual Studio compatibility guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.7).
See also the [5.7.4 hotfix announcement](https://forums.unrealengine.com/t/5-7-4-hotfix-released/2705041).

You will install Visual Studio first, then Unreal Engine. Keep these version
numbers handy when choosing downloads. More disk space may be needed as the
project grows.

## Step 4: install Visual Studio 2022

If Visual Studio 2022 is already installed, skip the install command and follow
the **Existing installation** instructions below.

For a new installation:

1. Open the Start menu and type **PowerShell**.
2. Right-click **Windows PowerShell** and select **Run as administrator**.
3. Accept the Windows permission prompt.
4. Paste the following command and press Enter. If winget asks you to accept its
   source/package terms, review and accept them to continue.

```powershell
winget install --id Microsoft.VisualStudio.2022.Community --exact --source winget --override "--passive --wait --norestart --add Microsoft.VisualStudio.Workload.NativeDesktop --add Microsoft.VisualStudio.Workload.NativeGame --add Microsoft.VisualStudio.Component.Windows11SDK.22621 --includeRecommended"
```

This installs Visual Studio 2022 with **Desktop development with C++**, **Game
development with C++**, their recommended components, and the selected Windows SDK.
Let installation finish and restart Windows if prompted. This command targets
VS 2022, rather than a newer Visual Studio product; it does not pin an individual
17.14 servicing patch.

**Existing installation:** open **Visual Studio Installer →
Visual Studio Community 2022 → Modify**. Select those two workloads, then check
**Individual components** for:

- MSVC v143 C++ x64/x86 build tools, version **14.44**.
- Windows 11 SDK **10.0.22621.0**. This SDK's product name includes Windows 11;
  it is also usable when building on a supported Windows 10 development machine.
- Visual Studio Tools for Unreal Engine, if available with the game workload.

**Check your result:** launch Visual Studio 2022 from the Start menu. You can
continue without opening a project. Use **Help → About Microsoft Visual Studio**
to verify version **17.14.x**.
If the C++ workload selected a different MSVC family, add 14.44 through Individual
components and report the installed versions before attempting the first build.

If `winget` is unavailable, use Microsoft's
[Visual Studio 2022 release history and download links](https://learn.microsoft.com/en-us/visualstudio/releases/2022/release-history)
to obtain the Community 2022 installer, then select the same workloads/components
in its UI.

**Next:** once Visual Studio opens and the workloads are installed, continue to
the Unreal installation.

Microsoft documents the [command-line installer options](https://learn.microsoft.com/en-us/visualstudio/install/use-command-line-parameters-to-install-visual-studio?view=vs-2022)
and [workload/component IDs](https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-community?view=vs-2022).

## Step 5: install Unreal Engine 5.7.4

1. Download **Epic Games Launcher** from the
   [official Unreal Engine download page](https://www.unrealengine.com/download).
2. Install the launcher and sign in to your Epic Games account.
3. Open the launcher's Unreal Engine tools/library area and choose to install
   another engine version. Depending on the launcher UI, this may be **Unreal
   Engine → Library → Engine Versions → +**, or the engine tools area under
   **Develop → Tools**.
4. Select **5.7.4** from the version dropdown before starting the download.
   If that version is unavailable, report the available choices before installing
   a replacement version.
5. Open the engine's installation **Options**. Keep **Core Components**,
   **Templates and Feature Packs**, and **Starter Content**. Retain Windows target
   support where offered. Other target platforms and editor debugging symbols
   are not needed for the first setup.
6. Choose an SSD folder, for example `C:\Program Files\Epic Games\UE_5.7`,
   and install. The folder name may omit the patch number; verify the actual
   version in the launcher/editor.
7. Launch the editor once and allow prerequisites and initial setup to finish.
   Check **Help → About Unreal Editor** for **5.7.4**.

**Check your result:** the editor should open its project browser. If the About
menu is not available there, create a temporary **Games → Blank** project in a
separate folder, open it, and check the version from the editor's Help menu.
This temporary project is only an installation check; it is not our shared game
project. Record the engine's installation folder for the next step.

The launcher handles the account login, license acceptance, and engine version
selection. Follow Epic's [engine installation guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine)
if the launcher layout differs.

## Step 6: send the final setup information

Return to Step 2 and run the PowerShell block again. It overwrites the earlier
report with your updated installation information. Send the updated file and fill
in this short checklist for your own PC:

```text
PC label (choose a nickname, e.g. Alex's desktop):
Role (develop/build, playtest only, or undecided):
GPU dedicated VRAM:
Installation drive is an SSD (yes/no/unsure):
Unreal Engine version:
Unreal Engine installation folder:
Visual Studio version:
Visual Studio opens successfully (yes/no/not installed):
Unreal Editor opens successfully (yes/no/not installed):
Installation errors, if any:
```

Each tester should send their own report. Copy any errors exactly so we can
diagnose them.

The next setup step is an authenticated Git/Git LFS checkout followed by the first
Windows build and packaging check. Installing these tools alone does not complete
ticket 01: a clean checkout must build successfully, and both testers must launch
the same packaged game without the editor before that ticket can be closed.
