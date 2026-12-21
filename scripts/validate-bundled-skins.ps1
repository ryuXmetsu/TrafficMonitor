param(
    [string]$SkinDirectory = (Join-Path $PSScriptRoot '../TrafficMonitor/skins')
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$names = @(1..23 | ForEach-Object { 'ryuX_{0:D2}' -f $_ })
foreach ($name in $names) {
    $folder = Join-Path $SkinDirectory $name
    $config = Join-Path $folder 'skin.xml'
    if (-not (Test-Path -LiteralPath $config)) { throw "Missing $config" }
    [xml]$skin = [IO.File]::ReadAllText($config)
    if ($skin.root.layout.no_label -ne '0' -or [int]$skin.root.skin.font.size -lt 10) {
        throw "Expected live-rendered labels and a readable font for $name"
    }
    foreach ($mode in 'l', 's') {
        $layout = $skin.root.layout.("layout_" + $mode)
        $width = [int]$layout.width
        $height = [int]$layout.height
        $imageName = if ($mode -eq 'l') { 'background_l.png' } else { 'background.png' }
        $image = [Drawing.Image]::FromFile((Join-Path $folder $imageName))
        try {
            if ($image.Width -ne ($width * 3) -or $image.Height -ne ($height * 3)) {
                throw "Background dimensions do not match $name/$mode"
            }
        } finally { $image.Dispose() }
        foreach ($item in $layout.ChildNodes | Where-Object NodeType -eq 'Element') {
            if ([int]$item.x -lt 0 -or [int]$item.y -lt 0 -or
                ([int]$item.x + [int]$item.width) -gt $width -or
                ([int]$item.y + [int]$skin.root.layout.text_height) -gt $height) {
                throw "Layout item outside background: $name/$mode/$($item.Name)"
            }
        }
    }
}
Write-Output "Validated $($names.Count) redesigned skin variants."
