<#
.SYNOPSIS
  GoldMomentumLearner - Echtdaten-Auswertung im MT5 Strategy Tester (alle Laeufe nacheinander).

.DESCRIPTION
  Berechnet den Testzeitraum (EndDate minus Years) und den Beginn des Abschlusstests
  (die letzten HoldoutFraction = 30 % des Zeitraums, auf 00:00 Serverzeit abgerundet),
  schreibt je Lauf eine .set-Datei (aus tester\sets, mit InpHoldoutStart und InpRunTag)
  nach <Datenordner>\MQL5\Profiles\Tester und eine .ini-Datei (aus GML_tester_template.ini)
  in das Arbeitsverzeichnis und startet terminal64.exe /config:<ini> fuer jeden Lauf
  nacheinander (ShutdownTerminal=1 beendet das Terminal nach jedem Test).

  Laeufe: Exit-Modus {TR, FT} x Variante {BASELINE, FROZEN, ADAPTIVE} (Hauptszenario) und
  Kostenstress (Kommission 14/Lot, Slippage 0.15) fuer {TR, FT} x {BASELINE, ADAPTIVE}.

  Der EA kopiert am Ende jedes Testerlaufs seine Journale nach
  %APPDATA%\MetaQuotes\Terminal\Common\Files\GML_Reports\<RunTag>_<EXIT>_<VAR>_<nonce>\ .
  Danach erstellt tools\report\gml_report.py den Bericht (Befehl wird am Ende ausgegeben,
  mit -RunReport direkt ausgefuehrt).

.PARAMETER TerminalPath
  Vollstaendiger Pfad zu terminal64.exe der MT5-Installation (Terminal vorher schliessen).
.PARAMETER Symbol
  Goldsymbol des Brokers inkl. Suffix (z. B. XAUUSD, XAUUSD.r, XAUUSDm, GOLD).
.PARAMETER EndDate
  Letzter Testtag (Standard: heute). Format z. B. 2026-11-30.
.PARAMETER Years
  Laenge des Testzeitraums in Jahren (Standard 3).
.PARAMETER HoldoutFraction
  Anteil des Zeitraums am Ende als Abschlusstest (Standard 0.30).
.PARAMETER Expert
  EA relativ zu <Datenordner>\MQL5\Experts (Standard GoldMomentumLearner.ex5).
.PARAMETER DataPath
  Datenordner des Terminals (Standard: automatisch ueber %APPDATA%\MetaQuotes\Terminal\*\origin.txt).
.PARAMETER Portable
  Terminal im Portable-Modus starten (Datenordner = Installationsordner).
.PARAMETER Only
  Nur diese Laeufe, z. B. -Only GML_TR_BASELINE,GML_TR_ADAPTIVE (Praefix GML_ optional).
.PARAMETER SkipStress
  Kostenstress-Laeufe auslassen.
.PARAMETER CommissionPerLot
  Kommission des Brokers je Lot Round-Turn in Kontowaehrung fuer die Hauptlaeufe (InpCommissionPerLot);
  Standard -1 = Wert der .set-Vorlage (7.0). Die Kostenstress-Laeufe behalten 14/Lot und Slippage 0.15.
.PARAMETER CompileEA
  GoldMomentumLearner.mq5 aus dem Repository nach MQL5\Experts kopieren und mit metaeditor64.exe kompilieren.
.PARAMETER Utf16
  .ini/.set als UTF-16LE (mit BOM) statt ASCII schreiben (falls das Terminal ASCII-Dateien ignoriert).
.PARAMETER DryRun
  Nur Dateien schreiben und Befehle anzeigen, kein Terminalstart.
.PARAMETER RunReport
  Nach den Laeufen gml_report.py ausfuehren (Python 3 mit numpy/pandas noetig).

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File .\tester\run_all_tests.ps1 -TerminalPath "C:\Program Files\MetaTrader 5\terminal64.exe" -Symbol XAUUSD

.EXAMPLE
  .\tester\run_all_tests.ps1 -TerminalPath "D:\MT5\terminal64.exe" -Symbol "XAUUSD.r" -EndDate 2026-11-30 -Years 3 -CompileEA -RunReport
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$TerminalPath,
    [string]$Symbol = "XAUUSD",
    [datetime]$EndDate = (Get-Date).Date,
    [ValidateRange(1, 20)][int]$Years = 3,
    [ValidateRange(0.05, 0.9)][double]$HoldoutFraction = 0.30,
    [string]$Expert = "GoldMomentumLearner.ex5",
    [string]$DataPath = "",
    [switch]$Portable,
    [string]$RunTagPrefix = "GML",
    [string[]]$Only = @(),
    [switch]$SkipStress,
    [ValidateRange(100, 100000000)][int]$Deposit = 10000,
    [string]$Currency = "USD",
    [string]$Leverage = "100",
    [ValidateRange(1, 10080)][int]$TimeoutMinutes = 720,
    [string]$WorkDir = "",
    [double]$CommissionPerLot = -1,
    [switch]$CompileEA,
    [switch]$Utf16,
    [switch]$DryRun,
    [switch]$RunReport,
    [string]$Python = ""
)

$ErrorActionPreference = "Stop"
$Inv = [System.Globalization.CultureInfo]::InvariantCulture
$ScriptDir = $PSScriptRoot
$RepoRoot = Split-Path -Parent $ScriptDir
$SetsDir = Join-Path $ScriptDir "sets"
$IniTemplate = Join-Path $ScriptDir "GML_tester_template.ini"
$ReportTool = Join-Path $RepoRoot "tools\report\gml_report.py"

# ------------------------------------------------------------------------------------------
# helpers
# ------------------------------------------------------------------------------------------
function Write-Info([string]$Text) { Write-Host $Text }
function Write-Warn([string]$Text) { Write-Host ("WARNUNG: " + $Text) -ForegroundColor Yellow }

function Write-TextFile([string]$Path, [string]$Text) {
    $dir = Split-Path -Parent $Path
    if ($dir -and -not (Test-Path -LiteralPath $dir)) {
        New-Item -ItemType Directory -Path $dir -Force | Out-Null
    }
    $norm = [regex]::Replace($Text, "`r?`n", "`r`n")
    if ($Utf16) {
        [System.IO.File]::WriteAllText($Path, $norm, [System.Text.Encoding]::Unicode)
    }
    else {
        foreach ($ch in $norm.ToCharArray()) {
            if ([int]$ch -gt 127) { throw ("Nicht-ASCII-Zeichen in " + $Path + " (Parameter pruefen)") }
        }
        [System.IO.File]::WriteAllText($Path, $norm, (New-Object System.Text.ASCIIEncoding))
    }
}

function Set-KeyValue([string]$Text, [string]$Key, [string]$Value) {
    # replace the value of "Key=..." (whole line, CR/LF safe); exactly one occurrence required
    $pattern = "(?m)^" + [regex]::Escape($Key) + "=[^\r\n]*"
    $count = ([regex]::Matches($Text, $pattern)).Count
    if ($count -ne 1) { throw ("Schluessel " + $Key + " kommt " + $count + "x vor (erwartet 1)") }
    return [regex]::Replace($Text, $pattern, ($Key + "=" + $Value.Replace('$', '$$')))
}

function Get-KeyValue([string]$Text, [string]$Key) {
    $m = [regex]::Match($Text, "(?m)^" + [regex]::Escape($Key) + "=([^\r\n]*)")
    if ($m.Success) { return $m.Groups[1].Value.Trim() }
    return $null
}

function Resolve-DataFolder([string]$TerminalExe, [string]$Explicit, [bool]$IsPortable) {
    if ($Explicit) {
        if (-not (Test-Path -LiteralPath $Explicit)) { throw ("DataPath nicht gefunden: " + $Explicit) }
        return @{ Path = (Resolve-Path -LiteralPath $Explicit).Path; Portable = $IsPortable }
    }
    $installDir = Split-Path -Parent $TerminalExe
    if ($IsPortable) { return @{ Path = $installDir; Portable = $true } }
    $root = Join-Path $env:APPDATA "MetaQuotes\Terminal"
    if (Test-Path -LiteralPath $root) {
        $trimChars = [char[]]@(' ', "`t", "`r", "`n", [char]0, '\')
        foreach ($d in (Get-ChildItem -LiteralPath $root -Directory -ErrorAction SilentlyContinue)) {
            $origin = Join-Path $d.FullName "origin.txt"
            if (-not (Test-Path -LiteralPath $origin)) { continue }
            $o = Get-Content -LiteralPath $origin -Raw -ErrorAction SilentlyContinue
            if (-not $o) { continue }
            if ([string]::Equals($o.Trim($trimChars), $installDir.Trim($trimChars), [System.StringComparison]::OrdinalIgnoreCase)) {
                return @{ Path = $d.FullName; Portable = $false }
            }
        }
    }
    if (Test-Path -LiteralPath (Join-Path $installDir "MQL5")) {
        Write-Warn ("Kein Datenordner in %APPDATA% gefunden - verwende Installationsordner (Portable-Modus): " + $installDir)
        return @{ Path = $installDir; Portable = $true }
    }
    throw ("Datenordner des Terminals nicht gefunden. Bitte -DataPath angeben (MT5: Datei > Dateiordner oeffnen).")
}

function Find-Python([string]$Explicit) {
    if ($Explicit) { return $Explicit }
    foreach ($cand in @("python", "py", "python3")) {
        $cmd = Get-Command $cand -ErrorAction SilentlyContinue
        if ($cmd) { return $cmd.Source }
    }
    return $null
}

# ------------------------------------------------------------------------------------------
# checks and period
# ------------------------------------------------------------------------------------------
if (-not (Test-Path -LiteralPath $TerminalPath)) { throw ("terminal64.exe nicht gefunden: " + $TerminalPath) }
$TerminalPath = (Resolve-Path -LiteralPath $TerminalPath).Path
if (-not (Test-Path -LiteralPath $IniTemplate)) { throw ("Vorlage fehlt: " + $IniTemplate) }
if (-not (Test-Path -LiteralPath $SetsDir)) { throw ("Ordner mit .set-Vorlagen fehlt: " + $SetsDir) }
if ($Symbol -notmatch '^[\x21-\x7E]+$') { throw ("Ungueltiges Symbol: " + $Symbol) }
if (($Symbol.ToUpper().IndexOf("XAU") -lt 0) -and ($Symbol.ToUpper().IndexOf("GOLD") -lt 0)) {
    Write-Warn ("Symbol " + $Symbol + " enthaelt weder XAU noch GOLD - der EA (InpRequireGoldSymbol=true) startet dann nicht.")
}

$df = Resolve-DataFolder $TerminalPath $DataPath ([bool]$Portable)
$DataFolder = $df.Path
$UsePortable = [bool]$df.Portable
$ProfilesDir = Join-Path $DataFolder "MQL5\Profiles\Tester"
$ExpertsDir = Join-Path $DataFolder "MQL5\Experts"
$CommonFiles = Join-Path $env:APPDATA "MetaQuotes\Terminal\Common\Files"
$ReportsRoot = Join-Path $CommonFiles "GML_Reports"

$ToDate = $EndDate.Date
$FromDate = $ToDate.AddYears(-$Years)
$spanTicks = ($ToDate - $FromDate).Ticks
$HoldoutDate = $FromDate.AddTicks([long]([double]$spanTicks * (1.0 - $HoldoutFraction))).Date
$Epoch = New-Object DateTime 1970, 1, 1, 0, 0, 0
$HoldoutSec = [long](($HoldoutDate - $Epoch).TotalSeconds)
$Stamp = (Get-Date).ToString("yyyyMMdd_HHmm", $Inv)
$TagMain = ($RunTagPrefix + "_" + $Stamp)
$TagStress = ($TagMain + "_STRESS")
if (-not $WorkDir) { $WorkDir = Join-Path $ScriptDir ("generated\" + $Stamp) }
if (-not (Test-Path -LiteralPath $WorkDir)) { New-Item -ItemType Directory -Path $WorkDir -Force | Out-Null }
$WorkDir = (Resolve-Path -LiteralPath $WorkDir).Path

$ExpertFile = $Expert
if (-not $ExpertFile.ToLower().EndsWith(".ex5")) { $ExpertFile = $ExpertFile + ".ex5" }
$ExpertPath = Join-Path $ExpertsDir $ExpertFile

Write-Info "GoldMomentumLearner - Strategy-Tester-Laeufe (reale Ticks)"
Write-Info ("  Terminal       : " + $TerminalPath + $(if ($UsePortable) { "  (/portable)" } else { "" }))
Write-Info ("  Datenordner    : " + $DataFolder)
Write-Info ("  Symbol         : " + $Symbol + "  (M5, Model=4 reale Ticks)")
Write-Info ("  Zeitraum       : " + $FromDate.ToString("yyyy.MM.dd", $Inv) + " - " + $ToDate.ToString("yyyy.MM.dd", $Inv) + " (" + $Years + " Jahre)")
Write-Info ("  Abschlusstest  : ab " + $HoldoutDate.ToString("yyyy.MM.dd", $Inv) + " 00:00 Serverzeit (InpHoldoutStart=" + $HoldoutSec + ", letzte " + [int][math]::Round($HoldoutFraction * 100) + " %)")
if ($CommissionPerLot -ge 0) { Write-Info ("  Kommission     : " + $CommissionPerLot.ToString($Inv) + " je Lot (Hauptlaeufe)") }
Write-Info ("  RunTags        : " + $TagMain + " / " + $TagStress)
Write-Info ("  Arbeitsordner  : " + $WorkDir)

# ------------------------------------------------------------------------------------------
# optional: compile the EA
# ------------------------------------------------------------------------------------------
if ($CompileEA) {
    $src = Join-Path $RepoRoot "GoldMomentumLearner.mq5"
    $dstDir = Split-Path -Parent $ExpertPath
    if (-not (Test-Path -LiteralPath $dstDir)) { New-Item -ItemType Directory -Path $dstDir -Force | Out-Null }
    $dst = [System.IO.Path]::ChangeExtension($ExpertPath, ".mq5")
    Copy-Item -LiteralPath $src -Destination $dst -Force
    $editor = Join-Path (Split-Path -Parent $TerminalPath) "metaeditor64.exe"
    if (-not (Test-Path -LiteralPath $editor)) { throw ("metaeditor64.exe nicht gefunden: " + $editor) }
    $log = Join-Path $WorkDir "compile.log"
    Write-Info ("Kompiliere " + $dst + " ...")
    if (-not $DryRun) {
        $argsCompile = "/compile:`"" + $dst + "`" /log:`"" + $log + "`""
        $pc = Start-Process -FilePath $editor -ArgumentList $argsCompile -PassThru
        $pc.WaitForExit()
        if (Test-Path -LiteralPath $log) {
            $logText = Get-Content -LiteralPath $log -Raw
            Write-Info ($logText.Trim())
            if ($logText -notmatch "(?i)\b0 errors?\b|result 0 error") { throw "Kompilierung fehlgeschlagen (siehe compile.log)" }
        }
        if (-not (Test-Path -LiteralPath $ExpertPath)) { throw ("Nach dem Kompilieren fehlt " + $ExpertPath) }
    }
}
if (-not (Test-Path -LiteralPath $ExpertPath)) {
    $msg = "EA nicht gefunden: " + $ExpertPath + " - GoldMomentumLearner.mq5 nach MQL5\Experts kopieren und in MetaEditor kompilieren (oder -CompileEA)."
    if ($DryRun) { Write-Warn $msg } else { throw $msg }
}

# ------------------------------------------------------------------------------------------
# run list
# ------------------------------------------------------------------------------------------
$AllRuns = @(
    @{ Name = "GML_TR_BASELINE";        Exit = "TR"; Var = "BASE";   Stress = $false },
    @{ Name = "GML_TR_FROZEN";          Exit = "TR"; Var = "FROZEN"; Stress = $false },
    @{ Name = "GML_TR_ADAPTIVE";        Exit = "TR"; Var = "ADAPT";  Stress = $false },
    @{ Name = "GML_FT_BASELINE";        Exit = "FT"; Var = "BASE";   Stress = $false },
    @{ Name = "GML_FT_FROZEN";          Exit = "FT"; Var = "FROZEN"; Stress = $false },
    @{ Name = "GML_FT_ADAPTIVE";        Exit = "FT"; Var = "ADAPT";  Stress = $false },
    @{ Name = "GML_TR_BASELINE_STRESS"; Exit = "TR"; Var = "BASE";   Stress = $true },
    @{ Name = "GML_TR_ADAPTIVE_STRESS"; Exit = "TR"; Var = "ADAPT";  Stress = $true },
    @{ Name = "GML_FT_BASELINE_STRESS"; Exit = "FT"; Var = "BASE";   Stress = $true },
    @{ Name = "GML_FT_ADAPTIVE_STRESS"; Exit = "FT"; Var = "ADAPT";  Stress = $true }
)
# powershell.exe -File passes "-Only a,b" as ONE string: split on commas/spaces
$OnlyList = @()
foreach ($o in $Only) {
    foreach ($part in ($o -split "[,; ]+")) {
        if ($part.Trim()) { $OnlyList += $part.Trim() }
    }
}
$Runs = @()
foreach ($r in $AllRuns) {
    if ($SkipStress -and $r.Stress) { continue }
    if ($OnlyList.Count -gt 0) {
        $hit = $false
        foreach ($o in $OnlyList) {
            if (($r.Name -ieq $o) -or ($r.Name -ieq ("GML_" + $o))) { $hit = $true }
        }
        if (-not $hit) { continue }
    }
    $Runs += $r
}
if ($Runs.Count -eq 0) { throw "Keine Laeufe ausgewaehlt (-Only/-SkipStress pruefen)." }

if (-not $DryRun) {
    $running = @(Get-Process -Name "terminal64" -ErrorAction SilentlyContinue | Where-Object {
            try { $_.Path -and ([string]::Equals($_.Path, $TerminalPath, [System.StringComparison]::OrdinalIgnoreCase)) } catch { $false }
        })
    if ($running.Count -gt 0) {
        throw "Dieses MetaTrader-5-Terminal laeuft bereits. Bitte schliessen - sonst wird /config ignoriert."
    }
}
if (-not (Test-Path -LiteralPath $ProfilesDir)) { New-Item -ItemType Directory -Path $ProfilesDir -Force | Out-Null }
$templateText = [System.IO.File]::ReadAllText($IniTemplate)

# ------------------------------------------------------------------------------------------
# execute
# ------------------------------------------------------------------------------------------
$Results = @()
$i = 0
foreach ($r in $Runs) {
    $i++
    $tag = $TagMain
    if ($r.Stress) { $tag = $TagStress }
    $setName = $r.Name + ".set"
    $setTemplate = Join-Path $SetsDir $setName
    if (-not (Test-Path -LiteralPath $setTemplate)) { throw ("Vorlage fehlt: " + $setTemplate) }
    $setText = [System.IO.File]::ReadAllText($setTemplate)
    $setText = Set-KeyValue $setText "InpHoldoutStart" ([string]$HoldoutSec)
    $setText = Set-KeyValue $setText "InpRunTag" $tag
    $setText = Set-KeyValue $setText "InpTradeOnlyHoldout" "true"
    if ((-not $r.Stress) -and ($CommissionPerLot -ge 0)) {
        $setText = Set-KeyValue $setText "InpCommissionPerLot" ($CommissionPerLot.ToString($Inv))
    }
    $setText = ("; " + $r.Name + " - erzeugt " + (Get-Date).ToString("yyyy.MM.dd HH:mm", $Inv) + " - Abschlusstest ab " + $HoldoutDate.ToString("yyyy.MM.dd", $Inv) + "`r`n") + $setText
    Write-TextFile (Join-Path $ProfilesDir $setName) $setText
    Write-TextFile (Join-Path $WorkDir $setName) $setText

    $reportRel = "reports\" + $tag + "_" + $r.Name
    $ini = $templateText
    $ini = $ini.Replace("{{EXPERT}}", $ExpertFile).Replace("{{SET_FILE}}", $setName).Replace("{{SYMBOL}}", $Symbol)
    $ini = $ini.Replace("{{FROM_DATE}}", $FromDate.ToString("yyyy.MM.dd", $Inv)).Replace("{{TO_DATE}}", $ToDate.ToString("yyyy.MM.dd", $Inv))
    $ini = $ini.Replace("{{REPORT}}", $reportRel)
    $ini = Set-KeyValue $ini "Deposit" ([string]$Deposit)
    $ini = Set-KeyValue $ini "Currency" $Currency
    $ini = Set-KeyValue $ini "Leverage" $Leverage
    if ($ini.Contains("{{")) { throw "Nicht ersetzter Platzhalter in der .ini-Vorlage" }
    $iniPath = Join-Path $WorkDir ($r.Name + ".ini")
    Write-TextFile $iniPath $ini
    $reportsDirAbs = Join-Path $DataFolder "reports"
    if (-not (Test-Path -LiteralPath $reportsDirAbs)) { New-Item -ItemType Directory -Path $reportsDirAbs -Force | Out-Null }

    $argLine = "/config:`"" + $iniPath + "`""
    if ($UsePortable) { $argLine = $argLine + " /portable" }
    Write-Info ""
    Write-Info ("[" + $i + "/" + $Runs.Count + "] " + $r.Name + "  (RunTag " + $tag + ")")
    Write-Info ("      " + $TerminalPath + " " + $argLine)
    $status = "DRYRUN"
    $minutes = 0.0
    $found = ""
    if (-not $DryRun) {
        $start = Get-Date
        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        $proc = Start-Process -FilePath $TerminalPath -ArgumentList $argLine -PassThru
        $done = $proc.WaitForExit($TimeoutMinutes * 60 * 1000)
        $sw.Stop()
        $minutes = [math]::Round($sw.Elapsed.TotalMinutes, 1)
        if (-not $done) {
            Write-Warn ("Zeitlimit " + $TimeoutMinutes + " min ueberschritten - Terminal wird beendet.")
            try { $proc.Kill() } catch { }
            $status = "TIMEOUT"
        }
        else {
            $status = "OK"
        }
        # result folder written by the EA in OnTester (Common\Files\GML_Reports)
        $pattern = $tag + "_" + $r.Exit + "_" + $r.Var + "_*"
        $dirs = @()
        if (Test-Path -LiteralPath $ReportsRoot) {
            $dirs = @(Get-ChildItem -LiteralPath $ReportsRoot -Directory -Filter $pattern -ErrorAction SilentlyContinue |
                    Where-Object { $_.LastWriteTime -ge $start.AddMinutes(-1) } | Sort-Object LastWriteTime)
        }
        if ($dirs.Count -eq 0) {
            Write-Warn ("Kein GML_Reports-Ordner " + $pattern + " gefunden. Tester-Journal pruefen (Datenordner\Tester\logs bzw. Agent-Logs).")
            if ($status -eq "OK") { $status = "KEIN_ERGEBNIS" }
        }
        else {
            $found = $dirs[$dirs.Count - 1].FullName
            $summary = Join-Path $found "summary.txt"
            $runInfo = Join-Path $found "run_info.csv"
            if (-not (Test-Path -LiteralPath $summary)) {
                Write-Warn ("summary.txt fehlt in " + $found)
                $status = "OHNE_SUMMARY"
            }
            if (Test-Path -LiteralPath $runInfo) {
                $ri = [System.IO.File]::ReadAllText($runInfo)
                $hoVal = $null
                $m = [regex]::Match($ri, "(?m)^InpHoldoutStart,([^\r\n]*)")
                if ($m.Success) { $hoVal = $m.Groups[1].Value.Trim() }
                if ($hoVal -ne [string]$HoldoutSec) {
                    Write-Warn ("InpHoldoutStart im Lauf = " + $hoVal + " (erwartet " + $HoldoutSec + "). Datetime-Format der .set pruefen (README).")
                    $status = "HOLDOUT_FALSCH"
                }
                $m = [regex]::Match($ri, "(?m)^symbol,([^\r\n]*)")
                if ($m.Success -and ($m.Groups[1].Value.Trim() -ne $Symbol)) {
                    Write-Warn ("Symbol im Lauf = " + $m.Groups[1].Value.Trim() + " (erwartet " + $Symbol + ")")
                }
            }
            Write-Info ("      Ergebnis: " + $found)
        }
        $htm = $null
        foreach ($ext in @(".htm", ".html", ".xml")) {
            $cand = Join-Path $DataFolder ($reportRel + $ext)
            if (Test-Path -LiteralPath $cand) { $htm = $cand }
        }
        if ($htm) { Write-Info ("      MT5-Bericht: " + $htm) }
        Write-Info ("      Dauer: " + $minutes + " min, Status " + $status)
    }
    $Results += New-Object PSObject -Property ([ordered]@{
            Run = $r.Name; RunTag = $tag; Status = $status; Minutes = $minutes; ReportDir = $found; Ini = $iniPath
        })
}

# ------------------------------------------------------------------------------------------
# summary and report command
# ------------------------------------------------------------------------------------------
$csv = Join-Path $WorkDir "runs_summary.csv"
$Results | Export-Csv -LiteralPath $csv -NoTypeInformation -Encoding ASCII
Write-Info ""
Write-Info "Zusammenfassung:"
$Results | Format-Table Run, Status, Minutes, ReportDir -AutoSize | Out-String -Width 220 | Write-Host
Write-Info ("Liste gespeichert: " + $csv)
Write-Info ""
Write-Info "Ergebnisse des EA (je Lauf ein Ordner mit summary.txt und den CSV-Journalen):"
Write-Info ("  " + $ReportsRoot + "\" + $TagMain + "_*")
Write-Info "MT5-Testberichte (HTML) des Terminals:"
Write-Info ("  " + (Join-Path $DataFolder "reports"))
$reportMd = Join-Path $WorkDir "GML_Bericht.md"
$reportJson = Join-Path $WorkDir "GML_Bericht.json"
$runsGlob = Join-Path $ReportsRoot ($TagMain + "_*")
$cmdLine = "python `"" + $ReportTool + "`" --runs `"" + $runsGlob + "`" --out `"" + $reportMd + "`" --json `"" + $reportJson + "`""
Write-Info ""
Write-Info "Bericht erstellen (Python 3 mit numpy und pandas):"
Write-Info ("  " + $cmdLine)
Write-Info ("  (Abschlusstest-Beginn wird aus run_info.csv gelesen; optional --holdout-start `"" + $HoldoutDate.ToString("yyyy.MM.dd", $Inv) + " 00:00`")")

if ($RunReport -and -not $DryRun) {
    $py = Find-Python $Python
    if (-not $py) {
        Write-Warn "Python nicht gefunden - Bericht bitte manuell mit obigem Befehl erstellen."
    }
    else {
        Write-Info ""
        Write-Info ("Starte " + $py + " ...")
        & $py $ReportTool --runs $runsGlob --out $reportMd --json $reportJson
        if ($LASTEXITCODE -ne 0) { Write-Warn ("gml_report.py Exit-Code " + $LASTEXITCODE) }
        else { Write-Info ("Bericht: " + $reportMd) }
    }
}
