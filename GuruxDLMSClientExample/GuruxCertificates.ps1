#requires -Version 7.4
# Local P-256 key and PKCS#10 operations for the DLMS example.
# The exchange file contains public data only. Lengths are UInt16 little-endian.
using namespace System.IO
using namespace System.Security.Cryptography
using namespace System.Security.Cryptography.X509Certificates
param([Parameter(Mandatory)][string]$Exchange)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$reader = [BinaryReader]::new([File]::OpenRead($Exchange))
try {
    $client = [Convert]::ToHexString($reader.ReadBytes(8))
    $server = [Convert]::ToHexString($reader.ReadBytes(8))
    if ($client.Length -ne 16 -or $server.Length -ne 16 -or $client -eq $server) { throw 'Invalid system titles.' }
    $requests = @()
    $publicKeys = @()
    $names = @("D$client", "A$client", "D$server", "A$server")
    $usage = @(1, 16, 1, 16)
    $keys = Join-Path (Get-Location) Keys
    $certs = Join-Path (Get-Location) Certificates
    [Directory]::CreateDirectory($keys) | Out-Null
    [Directory]::CreateDirectory($certs) | Out-Null
    for ($i=0; $i -lt 4; ++$i) {
        if ($i -lt 2) {
            $key = [ECDsa]::Create([ECCurve+NamedCurves]::nistP256)
            try {
                $request = [CertificateRequest]::new("CN=$client", $key, [HashAlgorithmName]::SHA256)
                $csr = $request.CreateSigningRequest()
                [File]::WriteAllText((Join-Path $keys ($names[$i]+'.pem')), $key.ExportPkcs8PrivateKeyPem())
            } finally { $key.Dispose() }
        } else {
            $csr = $reader.ReadBytes($reader.ReadUInt16())
            $request = [CertificateRequest]::LoadSigningRequest($csr, [HashAlgorithmName]::SHA256)
            if ($request.SubjectName.Name -ne "CN=$server") { throw 'Meter CSR subject mismatch.' }
        }
        $publicKeys += [Convert]::ToBase64String($request.PublicKey.ExportSubjectPublicKeyInfo())
        $requests += @{ KeyUsage = $usage[$i]; CSR = [Convert]::ToBase64String($csr) }
    }
} finally { $reader.Dispose() }
$payload = @{ Certificates = $requests } | ConvertTo-Json -Compress -Depth 4
$response = Invoke-RestMethod -Uri 'https://certificates.gurux.fi/api/CertificateGenerator' -Method Post -ContentType 'application/json' -Body $payload -MaximumRedirection 0 -TimeoutSec 60
if ($response.Certificates.Count -ne 4) { throw 'Expected four signed certificates.' }
$writer = [BinaryWriter]::new([File]::Create($Exchange))
try {
    for ($i=0; $i -lt 4; ++$i) {
        $raw = [Convert]::FromBase64String($response.Certificates[$i])
        $cert = [X509Certificate2]::new($raw)
        try {
            $expected = if ($i % 2 -eq 0) { [X509KeyUsageFlags]::DigitalSignature } else { [X509KeyUsageFlags]::KeyAgreement }
            if ($cert.Subject -ne ('CN=' + $names[$i].Substring(1)) -or
                $cert.Extensions['2.5.29.15'].KeyUsages -ne $expected -or
                [Convert]::ToBase64String($cert.PublicKey.ExportSubjectPublicKeyInfo()) -cne $publicKeys[$i]) {
                throw 'Signed certificate does not match the request.'
            }
            [File]::WriteAllText((Join-Path $certs ($names[$i]+'.pem')), $cert.ExportCertificatePem())
            # GetSerialNumber returns a little-endian unsigned magnitude.
            $number = $cert.GetSerialNumber()
            [Array]::Reverse($number)
            if ($number[0] -ge 128) { $number = [byte[]](@(0) + $number) }
            $serial = [byte[]](@(2, $number.Length) + $number)
            foreach ($value in $raw, $serial, $cert.IssuerName.RawData) {
                $writer.Write([uint16]$value.Length)
                $writer.Write([byte[]]$value)
            }
        } finally { $cert.Dispose() }
    }
} finally { $writer.Dispose() }
