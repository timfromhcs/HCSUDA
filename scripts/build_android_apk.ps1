# Headless Android APK build for SHWTY Mobile (no Gradle/Android Studio).
# Requires: Android SDK 35 with build-tools 35.0.1 + platform android-35, and JDK 17.
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot

$sdkCandidates = @(
    (Join-Path $env:LOCALAPPDATA 'Android\Sdk'),
    $env:ANDROID_SDK_ROOT,
    $env:ANDROID_HOME
) | Where-Object { $_ -and (Test-Path -LiteralPath $_) }
$sdk = $null
foreach ($candidate in $sdkCandidates) {
    if (Test-Path -LiteralPath (Join-Path $candidate 'build-tools\35.0.1\aapt2.exe')) {
        $sdk = $candidate
        break
    }
}
if (-not $sdk) { throw "no Android SDK with build-tools 35.0.1 found (checked: $($sdkCandidates -join ', '))" }
$buildTools = Join-Path $sdk 'build-tools\35.0.1'
$androidJar = Join-Path $sdk 'platforms\android-35\android.jar'
$aapt2 = Join-Path $buildTools 'aapt2.exe'
$d8 = Join-Path $buildTools 'd8.bat'
$zipAlign = Join-Path $buildTools 'zipalign.exe'
$apkSigner = Join-Path $buildTools 'apksigner.bat'

foreach ($tool in @($aapt2, $d8, $zipAlign, $apkSigner, $androidJar)) {
    if (-not (Test-Path -LiteralPath $tool)) { throw "missing Android tool: $tool" }
}
foreach ($exe in @('javac', 'jar')) {
    if (-not (Get-Command $exe -ErrorAction SilentlyContinue)) { throw "missing JDK tool: $exe" }
}

$appDir = Join-Path $repo 'android\shwty-mobile'
$work = Join-Path $repo 'logs\android-apk'
if (Test-Path -LiteralPath $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force -Path $work | Out-Null
$classesDir = Join-Path $work 'classes'
$dexDir = Join-Path $work 'dex'
New-Item -ItemType Directory -Force -Path $classesDir, $dexDir | Out-Null

$unsigned = Join-Path $work 'shwty-unsigned.apk'
$aligned = Join-Path $work 'shwty-aligned.apk'
$outDir = Join-Path $repo 'artifacts'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$outApk = Join-Path $outDir 'SHWTY-Mobile-v10.0.0.apk'

Write-Host '1/6 aapt2 link (manifest + no-resources)'
& $aapt2 link -o $unsigned --manifest (Join-Path $appDir 'AndroidManifest.xml') `
    -I $androidJar --min-sdk-version 24 --target-sdk-version 35 `
    --version-code 100000 --version-name 10.0.0
if ($LASTEXITCODE -ne 0) { throw "aapt2 link failed ($LASTEXITCODE)" }

Write-Host '2/6 javac (Java 8 bytecode)'
$sources = Get-ChildItem -Recurse -Filter *.java (Join-Path $appDir 'java') | ForEach-Object { $_.FullName }
& javac -source 8 -target 8 -encoding UTF-8 -classpath $androidJar -d $classesDir $sources
if ($LASTEXITCODE -ne 0) { throw "javac failed ($LASTEXITCODE)" }

Write-Host '3/6 d8 (dex)'
$classFiles = Get-ChildItem -Recurse -Filter *.class $classesDir | ForEach-Object { $_.FullName }
& $d8 --lib $androidJar --min-api 24 --output $dexDir $classFiles
if ($LASTEXITCODE -ne 0) { throw "d8 failed ($LASTEXITCODE)" }

Write-Host '4/6 add classes.dex'
& jar --update --file $unsigned -C $dexDir 'classes.dex'
if ($LASTEXITCODE -ne 0) { throw "jar update failed ($LASTEXITCODE)" }

Write-Host '5/6 zipalign'
& $zipAlign -f 4 $unsigned $aligned
if ($LASTEXITCODE -ne 0) { throw "zipalign failed ($LASTEXITCODE)" }

Write-Host '6/6 apksigner (debug keystore)'
$keystore = Join-Path $env:USERPROFILE '.android\debug.keystore'
if (-not (Test-Path -LiteralPath $keystore)) {
    & keytool -genkeypair -keystore $keystore -alias androiddebugkey -storepass android `
        -keypass android -keyalg RSA -keysize 2048 -validity 10000 `
        -dname 'CN=Android Debug,O=Android,C=US'
    if ($LASTEXITCODE -ne 0) { throw "keytool failed ($LASTEXITCODE)" }
}
& $apkSigner sign --ks $keystore --ks-pass pass:android --ks-key-alias androiddebugkey `
    --key-pass pass:android --out $outApk $aligned
if ($LASTEXITCODE -ne 0) { throw "apksigner failed ($LASTEXITCODE)" }

$hash = (Get-FileHash -Algorithm SHA256 $outApk).Hash.ToLowerInvariant()
"$hash  SHWTY-Mobile-v10.0.0.apk" | Set-Content -Encoding ascii "$outApk.sha256"
$size = (Get-Item $outApk).Length
Write-Host "APK_BUILD_PASS bytes=$size sha256=$($hash.Substring(0, 16))..."
Write-Host "artifact: $outApk (debug-signed, not release-signed)"
