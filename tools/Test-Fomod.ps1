[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Archive,
    [Parameter(Mandatory)][string]$Schema
)
$ErrorActionPreference = 'Stop'
# Match FomodInstaller's XmlScriptType.StringStream: decode source bytes, remove
# its declared encoding, and write UTF-16BE with BOM before XSD validation.
$zip = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Archive).Path)
try {
    foreach ($name in @('fomod/ModuleConfig.xml', 'fomod/info.xml')) {
        $entry = $zip.GetEntry($name)
        if ($null -eq $entry) { throw "Missing $name" }
        $bytes = [IO.MemoryStream]::new()
        $entryStream = $entry.Open()
        try { $entryStream.CopyTo($bytes) } finally { $entryStream.Dispose() }
        $raw = $bytes.ToArray()
        $bytes.Dispose()
        $xml = [Text.UTF8Encoding]::new($false, $true).GetString($raw)
        if (!$xml.StartsWith('<?xml version="1.0" encoding="utf-8"?>')) {
            throw "$name has a noncanonical XML declaration"
        }
        $rewritten = [regex]::Replace($xml, '^([^>]*)encoding="[^"]+"', '$1')
        $stream = [IO.MemoryStream]::new()
        $writer = [IO.StreamWriter]::new($stream, [Text.UnicodeEncoding]::new($true, $true))
        try {
            $writer.Write($rewritten)
            $writer.Flush()
            $stream.Position = 0
            $settings = [Xml.XmlReaderSettings]::new()
            if ($name -eq 'fomod/ModuleConfig.xml') {
                $settings.ValidationType = [Xml.ValidationType]::Schema
                [void]$settings.Schemas.Add($null, (Resolve-Path -LiteralPath $Schema).Path)
            }
            $reader = [Xml.XmlReader]::Create($stream, $settings)
            try { while ($reader.Read()) {} } finally { $reader.Dispose() }
        } finally { $writer.Dispose() }
        Write-Output "$name : Vortex-compatible XML validation passed"
    }
} finally { $zip.Dispose() }
