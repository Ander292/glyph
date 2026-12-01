param (
    [string]$mode = "full",
    [string]$endPath = ""
)
# full, run, build, buildP
$RootDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$CodeDir = Join-Path $RootDir "code"
$Program = "build/glyph.exe"

$OutPath = Join-Path "$RootDir" "$Program"

$Sources = @(
    "main.c"

    "input_parser.c"
    "system/io.c"

    "res/res.c"

    "string/string_buffer_a.c"
    "string/string_buffer_u32.c"
    "string/string_buffer_shared.c"
    "string/string_list.c"
)

$IncludeDirs = @(
    "."
)

$Flags = @(
    "-masm=intel"
    "-DWINDOWS"
    "-std=c23"
)
$FlagsDebug = @(
    "-g"
    "-DDEBUG"
)
$FlagsProd = @(
    "-O2"
)

$Sources = $Sources | ForEach-Object { Join-Path "$CodeDir" "$_" }
$IncludeFlags = $IncludeFlags | ForEach-Object { "-I$CodeDir" + "$_" }

# echo $Sources
# echo $IncludeFlags

if($mode -eq "build" -OR $mode -eq "full"){
    gcc $Sources $IncludeFlags $Flags $FlagsDebug -o $OutPath
}
if($mode -eq "buildP"){
    gcc $Sources $IncludeFlags $Flags $FlagsProd -o $OutPath
}
if($mode -eq "run" -OR $mode -eq "full"){
    if($endPath -eq ""){
        & $OutPath
    }else{
        & $OutPath $endPath
    }
}
if($mode -eq "update"){
    if($endPath -eq ""){
        cp "$OutPath" "C:\\bin\"
    }else{
        cp "$OutPath" "$endPath"
    }
}

# $ProjectName = "glyph"

# # Directories

# $RootDir            = Split-Path -Parent    $MyInvocation.MyCommand.Path

# $SrcDir             = Join-Path $RootDir    "src"
# $IncludeDir         = Join-Path $RootDir    "include"
# $AssetsDir          = Join-Path $RootDir    "assets"
# $ResourceDir        = Join-Path $RootDir    "resources"

# $BuildDir           = Join-Path $RootDir    "build"
# $BinDir             = Join-Path $BuildDir   "bin"
# $ObjDir             = Join-Path $BuildDir   "obj"

# $ResourcesObj       = Join-Path $ObjDir     "resource.obj"
# $OutputExe          = Join-Path $BinDir     "$ProjectName.exe"

# # Source arrays

# [array]$Sources     = Get-ChildItem "$SrcDir\*.c"       | ForEach-Object { $_.FullName }

# [array]$ObjC        = Get-ChildItem "$SrcDir\*.c"       | ForEach-Object { $_.BaseName + ".obj"}

# [array]$Resources   = Get-ChildItem "$ResourceDir\*.rc" | ForEach-Object { $_.FullName }


# #Making folders if they arent present:

# New-Item -ItemType Directory -Force -Path $SrcDir       | Out-Null
# New-Item -ItemType Directory -Force -Path $IncludeDir   | Out-Null
# New-Item -ItemType Directory -Force -Path $AssetsDir    | Out-Null
# New-Item -ItemType Directory -Force -Path $ResourceDir  | Out-Null

# New-Item -ItemType Directory -Force -Path $BuildDir     | Out-Null
# New-Item -ItemType Directory -Force -Path $BinDir       | Out-Null
# New-Item -ItemType Directory -Force -Path $ObjDir       | Out-Null

# #Flags that are included based on which libraries are there
# $IncludeFlags = @(
#     "-I$IncludeDir"
# )

# #Flags for special libraries (if there are any)
# $LibFlags = @(
# )

# $CompilationFlagsOrd = @(
#     #"-Wall"
#     #"-pedantic"
#     "-Wextra"
#     #"-Wconversion"
#     #"-Wundef"
#     #"-Wstrict-overflow=5"
#     "-fdiagnostics-show-option"
#     "-g"
#     #"-O2"
#     #"-fsanitize=address"
#     "-DWINDOWS"
#     "-Dx86"
#     # "-masm=intel"
# )

# $CompilationFlagsProd = @(
#     #"-Wall"
#     #"-pedantic"
#     "-Wextra"
#     #"-Wconversion"
#     #"-Wundef"
#     #"-Wstrict-overflow=5"
#     "-fdiagnostics-show-option"
#     #"-g"
#     "-O2"
#     #"-fsanitize=address"
#     "-DWINDOWS"
#     "-Dx86"
#     #"-s"
#     # "-masm=intel"
#     # "-Wl,-s"
# )

# $CompilationFlags = @()
# $ExtraFlags = @()

# # Extra flags for the linking stage
# $ExtraFlagsOrd = @(
#     "-pedantic"
#     "-m64"
#     # "-s"
#     #"-m32"
# )

# $ExtraFlagsProd = @(
#     "-pedantic"
#     "-m64"
#     "-Wl,-s"
#     #"-m32"
# )

# if( ($mode -eq "build") -OR ($mode -eq "full") ){
#     $CompilationFlags = $CompilationFlagsOrd
#     $ExtraFlags = $ExtraFlagsOrd
# }
# elseif( ($mode -eq "buildP") ){
#     $CompilationFlags = $CompilationFlagsProd
#     $ExtraFlags = $ExtraFlagsProd
# }

# if( ( $mode -eq "full" ) -OR ( $mode -eq "build" ) -OR ( $mode -eq "buildP") ){

#     # Compiling c code into obj files
#     Write-Host "Compiling c files..."
#     $i = 0
#     $Sources.ForEach({
#         $CurrentObj     = Join-Path     $ObjDir  $ObjC[$i]

#         gcc `
#             $IncludeFlags `
#             $_ `
#             $CompilationFlags `
#             -c `
#             -o `
#             $CurrentObj
        
#         $i++
#         if ($LASTEXITCODE -ne 0) {Write-Error "Error compiling $_"}
#     })

#     # Compiling resources into a windows resource file:

#     Write-Host "Preparing resources..."
#     #-F pe-i386 -D USE_X86_MODE `
#     windres `
#         $Resources `
#         -O `
#         coff `
#         -o `
#         $ResourcesObj


#     # Fetching every obj file that was produced as a result
#     [array]$Objs        = Get-ChildItem "$ObjDir\*.obj"         | ForEach-Object { $_.FullName }


#     # Linking stage
#     Write-Host "Linking..."
#     gcc `
#         $Objs `
#         $IncludeFlags `
#         $LibFlags `
#         $ExtraFlags `
#         -o $OutputExe

#     if ($LASTEXITCODE -ne 0) {
#         Write-Error "Compilation fajled!"
#         exit(1)
#     }

#     Write-Host "Compilation was sucessful!"

    
# }

# # I added mine to path and I hate copying it to C:\bin manually
# if ( $mode -eq "update" ) {
#         Copy-Item $OutputExe "C:\bin\" -Force
# }

# if ( ( $mode -eq "full" ) -OR ( $mode -eq "run" ) ) {
#     #$ProgramPath = Read-Host "Input file name to open"
#     Write-Host "Running program..."
#     #& "$OutputExe" $ProgramPath
#     & $OutputExe ".\Lana.txt"
# }