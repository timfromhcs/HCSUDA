# V39-000: sign a release binary with a locally generated self-signed
# code-signing certificate (CurrentUser store). The private key NEVER
# enters the repo. Status is reported verbatim: a self-signed chain is
# untrusted by design (no SmartScreen reputation) — see
# docs/v38/SIGNING_OPTIONS.md. For a trusted chain use Azure Artifact
# Signing (owner account required) or an OV/EV certificate from a CA.
param(
    [Parameter(Mandatory = $true)][string]$File,
    [string]$Subject = "CN=HCSUDA Self-Built",
    [string]$TimestampServer = "http://timestamp.digicert.com"
)
$ErrorActionPreference = "Stop"

$cert = Get-ChildItem Cert:\CurrentUser\My |
    Where-Object { $_.Subject -eq $Subject -and $_.HasPrivateKey } |
    Sort-Object NotAfter -Descending | Select-Object -First 1
if (-not $cert) {
    Write-Host "Creating self-signed code-signing certificate: $Subject"
    $cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject $Subject `
        -KeyAlgorithm RSA -KeyLength 2048 -HashAlgorithm SHA256 `
        -KeyExportPolicy Exportable -CertStoreLocation Cert:\CurrentUser\My `
        -NotAfter (Get-Date).AddYears(3)
}
Write-Host "cert thumbprint: $($cert.Thumbprint)  subject: $($cert.Subject)  notAfter: $($cert.NotAfter)"

$signtool = Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\bin\*\x64\signtool.exe" |
    Sort-Object FullName -Descending | Select-Object -First 1
if (-not $signtool) { throw "signtool.exe not found under Windows Kits" }

& $signtool.FullName sign /fd SHA256 /sha1 $cert.Thumbprint /tr $TimestampServer /td SHA256 $File
if ($LASTEXITCODE -ne 0) { throw "signtool sign failed ($LASTEXITCODE)" }

$sig = Get-AuthenticodeSignature $File
Write-Host "signature status: $($sig.Status)  signer: $($sig.SignerCertificate.Subject)  sha256: $((Get-FileHash $File -Algorithm SHA256).Hash)"
Write-Host "NOTE: self-signed chain is UNTRUSTED by design (Status above may be UnknownError/UntrustedRoot)."
$ErrorActionPreference = "Continue"
& $signtool.FullName verify /pa $File 2>&1 | Select-Object -Last 3
Write-Host "signtool verify exit: $LASTEXITCODE (chain-trust failures are expected for self-signed; digest validity is what matters)"
$ErrorActionPreference = "Stop"
