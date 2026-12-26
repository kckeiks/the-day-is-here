# Walkthrough: prepare your Windows PC for The Day Is Here

Both of you will develop and build the game on your Windows PCs. Complete this
walkthrough on each PC to install the same Unreal Engine and Visual Studio
toolchain and collect the information needed to check your setup.

The report is for **Codex, the coding assistant helping us set up this project**.
Each developer should share their own report in their Codex conversation about
The Day Is Here. It lets Codex check hardware suitability, find missing or
incompatible tools, and give instructions for that specific PC before the first
Windows build. Running the commands only saves a local file; it does not upload
or send anything automatically.

**Before continuing:** plan for **200 GB of free SSD
space** for the initial tools, project, caches, and packaged builds. This is our
working allowance, not an exact installer size.

## Step 1: collect your Windows and hardware information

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

Keep this report for the final check in Step 5. If you need help choosing an
installation drive or resolving an error before then, attach the file to your
Codex conversation about this project now, or open it in Notepad and paste its
contents into that chat. Include these details so Codex can assess storage and
graphics requirements and tailor the setup instructions:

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

**If a command reports an error:** keep the output and include the exact error
when sharing the report with Codex. Missing tools are useful information; you do not need to install them
just to complete this step.

**Next:** check the installed tools, then install anything missing.

## Step 2: read the tool checks and install what is missing

Open **Start → Windows PowerShell** (ordinary PowerShell is fine; no administrator
access needed). Paste this entire block and press Enter. It checks this PC and
prints a result for each tool, so you do not need to search the earlier report.
Run it again after installing missing tools.

`PASS` means the requested installation files or command were detected. It does
not replace the first Unreal compile/package test. `MISSING` tells you which
installation step to follow. `INFO` records a tool that needs no immediate action.
Missing tools are expected on a PC that has not been set up yet.

```powershell
& {
    # Find VS 2022 17.14 even when its compiler is not on PowerShell's PATH.
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vsInstalls = @()
    if (Test-Path $vswhere) {
        $vsJson = & $vswhere -products '*' -version '[17.14,17.15)' -format json
        $vsInstalls = @($vsJson | ConvertFrom-Json | Where-Object {
            $_.isComplete -and $_.isLaunchable
        })
    }
    if ($vsInstalls.Count -gt 0) {
        foreach ($vs in $vsInstalls) {
            Write-Host "PASS Visual Studio $($vs.installationVersion): $($vs.installationPath)"
        }
    } else {
        Write-Host 'MISSING Visual Studio 2022 17.14: follow Step 3.'
    }

    $compilers = @(
        foreach ($vs in $vsInstalls) {
            $msvcRoot = Join-Path $vs.installationPath 'VC\Tools\MSVC'
            if (Test-Path $msvcRoot) {
                Get-ChildItem $msvcRoot -Directory -Filter '14.44.*' | ForEach-Object {
                    $compiler = Join-Path $_.FullName 'bin\Hostx64\x64\cl.exe'
                    if (Test-Path $compiler) { $compiler }
                }
            }
        }
    )
    if ($compilers.Count -gt 0) {
        foreach ($compiler in $compilers) {
            $version = (Get-Item $compiler).VersionInfo.FileVersion
            Write-Host "PASS MSVC 14.44 x64 compiler: $compiler (file version $version)"
        }
    } else {
        Write-Host 'MISSING MSVC 14.44 x64 compiler in VS 17.14: follow Step 3, Individual components.'
    }

    $sdkRoot = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10'
    $sdkFiles = 'Include\10.0.22621.0\um\Windows.h',
        'Include\10.0.22621.0\ucrt\stdio.h',
        'Lib\10.0.22621.0\um\x64\kernel32.lib',
        'Lib\10.0.22621.0\ucrt\x64\ucrt.lib',
        'bin\10.0.22621.0\x64\rc.exe'
    $missingSdkFiles = @($sdkFiles | Where-Object {
        -not (Test-Path (Join-Path $sdkRoot $_))
    })
    if ($missingSdkFiles.Count -eq 0) {
        Write-Host 'PASS Windows SDK 10.0.22621.0: headers, x64 libraries and resource compiler detected.'
    } else {
        Write-Host 'MISSING Windows SDK 10.0.22621.0 components: follow Step 3, Individual components.'
        $missingSdkFiles | ForEach-Object { Write-Host "  Missing: $_" }
    }

    if (Get-Command git -CommandType Application -ErrorAction SilentlyContinue) {
        $gitVersion = & git --version 2>&1
        if ($LASTEXITCODE -eq 0) {
            Write-Host "PASS Git: $gitVersion"
            $lfsVersion = & git lfs version 2>&1
            if ($LASTEXITCODE -eq 0) {
                Write-Host "PASS Git LFS: $lfsVersion"
            } else {
                Write-Host 'MISSING Git LFS: use the Git LFS installation link below.'
            }
        } else {
            Write-Host 'MISSING working Git command: reinstall Git using the instructions below.'
        }
    } else {
        Write-Host 'MISSING Git: run the Git installation command below, then reopen PowerShell.'
    }

    if (Get-Command dotnet -CommandType Application -ErrorAction SilentlyContinue) {
        $sdks = @(& dotnet --list-sdks 2>&1)
        if ($LASTEXITCODE -eq 0 -and $sdks.Count -gt 0) {
            Write-Host 'INFO System .NET SDKs detected:'
            $sdks | ForEach-Object { Write-Host "  $_" }
        } else {
            Write-Host 'INFO No working system .NET SDK detected. See the .NET guidance below.'
        }
    } else {
        Write-Host 'INFO No dotnet command on PATH. See the .NET guidance below.'
    }

    if (Get-Command winget -CommandType Application -ErrorAction SilentlyContinue) {
        Write-Host 'INFO winget detected; you can use the installation commands below.'
    } else {
        Write-Host 'INFO winget not detected; use the linked manual installers below.'
    }
}
```

**Check your result:** a configured PC should print `PASS` for Visual Studio,
MSVC, Windows SDK, Git, and Git LFS. For example:

```text
PASS Visual Studio 17.14...: C:\Program Files\Microsoft Visual Studio\2022\Community
PASS MSVC 14.44 x64 compiler: ...\cl.exe (file version ...)
PASS Windows SDK 10.0.22621.0: headers, x64 libraries and resource compiler detected.
PASS Git: git version ...
PASS Git LFS: git-lfs/...
```

If you see `MISSING`, use its instruction and the installation links below.
The checks use the standard Visual Studio Installer and Windows SDK locations;
if you installed those components in custom locations, paste the output and those
paths into your Codex project chat before reinstalling them. This block only inspects files and runs version
commands; it does not install or change anything.

### What to do about each result

- **Visual Studio, C++ compiler, or Windows SDK marked `MISSING`:** follow Step 3
  to install or modify Visual Studio, then rerun the block above.
- **`cl.exe` not found on PATH:** this is normal in ordinary PowerShell, even with
  Visual Studio installed. Use the `PASS MSVC` result above for this check.
  To inspect the actual compiler, open **x64 Native Tools Command Prompt for
  VS 2022** from Start and run `cl`. It prints the compiler version and may then
  report that no source file was supplied; that is expected for this check.
- **.NET/C#:** `dotnet --list-sdks` lists installed SDKs. An empty SDK list means
  the command is installed but no system SDK is available. Report what you see;
  use Unreal's supplied build tooling first rather than installing unrelated SDK
  versions. UE 5.9 provides bundled .NET 10 build tooling; no separate SDK installation is initially required. If another build specifically requests .NET 8, use the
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

- **Unreal Engine: 5.9.0**, the pinned release, installed through Epic Games Launcher.
- **Visual Studio Community 2022: 17.14**, with the latest available 17.14 servicing update.
- **MSVC v143: 14.44 toolset family**. UE 5.9 supports MSVC 14.38 or newer; installed toolset folder and compiler version numbers may differ.
- **Windows SDK: 10.0.22621.0**, selected explicitly below.

These are the proposed project baseline; the Windows build has not yet been
validated. Use these versions together before changing the engine/toolchain.
Epic recommends VS 2026 for UE 5.9 but documents VS 2022 17.14 as the minimum, MSVC 14.38 as the minimum, and Windows SDK 10.0.22621.0 as the minimum. See the [UE 5.9 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes).

You will install Visual Studio first, then Unreal Engine. Keep these version
numbers handy when choosing downloads. More disk space may be needed as the
project grows.

## Step 3: install Visual Studio 2022

If Visual Studio 2022 is already installed, skip the install command and follow
the **Existing installation** instructions below.

For a new installation:

1. Open the Start menu and type **PowerShell**.
2. Right-click **Windows PowerShell** and select **Run as administrator**.
3. Accept the Windows permission prompt.
4. Paste the following command and press Enter. If winget asks you to accept its
   source/package terms, review and accept them to continue.

```powershell
winget install --id Microsoft.VisualStudio.2022.Community --exact --source winget --override "--passive --wait --norestart --add Microsoft.VisualStudio.Workload.NativeDesktop --add Microsoft.VisualStudio.Workload.NativeGame --add Microsoft.VisualStudio.Component.Windows11SDK.22621 --add Microsoft.Net.Component.4.8.SDK --includeRecommended"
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
- .NET Framework 4.8 SDK for Unreal's SwarmInterface build module.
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

## Step 4: install Unreal Engine 5.9.0

1. Download **Epic Games Launcher** from the
   [official Unreal Engine download page](https://www.unrealengine.com/download).
2. Install the launcher and sign in to your Epic Games account.
3. Open the launcher's Unreal Engine tools/library area and choose to install
   another engine version. Depending on the launcher UI, this may be **Unreal
   Engine → Library → Engine Versions → +**, or the engine tools area under
   **Develop → Tools**.
4. Select **5.9.0** from the version dropdown before starting the download.
   If that version is unavailable, report the available choices before installing
   a replacement version.
5. Open the engine's installation **Options**. Keep **Core Components**,
   **Templates and Feature Packs**, and **Starter Content**. Retain Windows target
   support where offered. Other target platforms and editor debugging symbols
   are not needed for the first setup.
6. Choose an SSD folder, for example `C:\Program Files\Epic Games\UE_5.9`,
   and install. The folder name may omit the patch number; verify the actual
   version in the launcher/editor.
7. Launch the editor once and allow prerequisites and initial setup to finish.
   Check **Help → About Unreal Editor** for **5.9.0**.

**Check your result:** the editor should open its project browser. If the About
menu is not available there, create a temporary **Games → Blank** project in a
separate folder, open it, and check the version from the editor's Help menu.
This temporary project is only an installation check; it is not our shared game
project. Record the engine's installation folder for the next step.

The launcher handles the account login, license acceptance, and engine version
selection. Follow Epic's [engine installation guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine)
if the launcher layout differs.

## Step 5: ask Codex to verify your PC's setup

Return to Step 1 and run the PowerShell block again. It overwrites the earlier
report with your updated installation information. Then:

1. Open your **Codex conversation for The Day Is Here**. The person already
   working with Codex can use the existing project chat. Your friend can start
   their own Codex chat and provide the repository link below for context.
2. Attach `the-day-is-here-windows-info.txt` from your user folder. Alternatively,
   open the file in Notepad and copy its contents into the chat.
3. Paste the results of the Step 2 tool checks, followed by this request:

   > I'm setting up a Windows PC to develop and build The Day Is Here.
   > The repository is https://github.com/kckeiks/the-day-is-here; follow its
   > TOOL-INSTALLATION.md. Review my environment report and tool-check results
   > against the documented versions. Tell me what is missing or incompatible
   > and the exact steps to fix it before we attempt the first Unreal build.

4. Fill in and include this checklist for your own PC:

```text
PC label (choose a nickname, e.g. Alex's desktop):
GPU dedicated VRAM:
Installation drive is an SSD (yes/no/unsure):
Unreal Engine version:
Unreal Engine installation folder:
Visual Studio version:
Visual Studio opens successfully (yes/no/not installed):
Unreal Editor opens successfully (yes/no/not installed):
Installation errors, if any:
```

**Why send it:** Codex uses the report to compare your installed engine, compiler,
SDK, and Git tools with the project's baseline, flag hardware/storage constraints,
and diagnose installation errors. This avoids guessing about your PC or starting
a build with missing tools. The report helps assess readiness; a successful
compile and packaged launch are still required to prove the setup works.

Each developer should share their own report in their own project chat, because
the two PCs may need different fixes. Copy any errors exactly. If your friend's
Codex cannot access the private repository, they can paste this walkthrough into
their chat as context instead; they do not need to make the repository public.

The next setup step is an authenticated Git/Git LFS checkout followed by the first
Windows build and packaging check. Installing these tools alone does not complete
ticket 01: a clean checkout must build successfully, and both testers must launch
the same packaged game without the editor before that ticket can be closed.
