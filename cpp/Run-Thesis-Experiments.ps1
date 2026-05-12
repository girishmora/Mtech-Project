$ErrorActionPreference = "Stop"

$runners = @(
    "run_DcOrient.cpp",
    "run_SmallBucket.cpp",
    "run_BigBucket.cpp",
    "run_SmallBucket_Hybrid.cpp",
    "run_BigBucket_Hybrid.cpp",
    "run_StaticGreedy.cpp"
)

$outDir = "Thesis_Experiments"
$graphDir = "graphs"
$resultsDir = "Thesis_Results"

if (-not (Test-Path $resultsDir)) {
    New-Item -ItemType Directory -Path $resultsDir | Out-Null
}

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host " Compiling Thesis Algorithms" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan

foreach ($r in $runners) {
    $src = "$outDir\$r"
    $exe = "$outDir\$($r.Replace('.cpp', '.exe'))"
    Write-Host "Compiling $r ..."
    # Use g++ with O3 optimization for maximum performance
    g++ -O3 -std=c++17 $src -o $exe
}

Write-Host "`n==========================================" -ForegroundColor Cyan
Write-Host " Running Standard Benchmark (Exp 1-4)" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan

$standardCsv = "$resultsDir\Standard_Benchmark_Results.csv"
"Graph,Algorithm,Vertices,Edges,Colors,Recolorings,Time_ms,Valid" | Out-File $standardCsv -Encoding utf8

$graphs = Get-ChildItem -Path $graphDir -Filter "*.col"

if ($graphs.Count -eq 0) {
    Write-Host "No .col graphs found in .\$graphDir. Please run download_graphs.ps1 first!" -ForegroundColor Red
    exit
}

foreach ($g in $graphs) {
    Write-Host "Processing graph: $($g.Name)" -ForegroundColor Yellow
    foreach ($r in $runners) {
        $exe = "$outDir\$($r.Replace('.cpp', '.exe'))"
        Write-Host "  -> Running $($r.Replace('.cpp',''))"
        
        # Run standard mode
        $output = & $exe $g.FullName
        $output | Out-File $standardCsv -Append -Encoding utf8
    }
}

Write-Host "`n==========================================" -ForegroundColor Cyan
Write-Host " Running Parameter 'd' Tests (Exp 5)" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan

# Test specific graphs for d parameter sensitivity. 
# I am using DSJC125.1.col based on your first semester report graphs.
$paramGraph = "$graphDir\DSJC125.1.col"

if (Test-Path $paramGraph) {
    $paramCsv = "$resultsDir\Parameter_D_Results.csv"
    "Algorithm,d,Colors,Avg_Recolorings,Time_ms" | Out-File $paramCsv -Encoding utf8
    
    # We only run parameter tests on algorithms that utilize d
    $paramRunners = @("run_SmallBucket.exe", "run_BigBucket.exe", "run_SmallBucket_Hybrid.exe", "run_BigBucket_Hybrid.exe")
    
    $d_values = @(2, 3, 4, 5, 6, 7, 8)
    
    Write-Host "Testing parameter 'd' on DSJC125.1.col" -ForegroundColor Yellow
    foreach ($r in $paramRunners) {
        $exe = "$outDir\$r"
        $algoName = $r.Replace('run_','').Replace('.exe','')
        foreach ($d in $d_values) {
            Write-Host "  -> $algoName (d=$d)"
            $output = & $exe $paramGraph $d
            # $output will be: "d,max_colors,avg_recolors,time_ms"
            "$algoName,$output" | Out-File $paramCsv -Append -Encoding utf8
        }
    }
} else {
    Write-Host "Graph DSJC125.1.col not found. Skipping Experiment 5." -ForegroundColor Red
}

Write-Host "`n==========================================" -ForegroundColor Green
Write-Host " EXPERIMENTS COMPLETE! 🎉" -ForegroundColor Green
Write-Host " Results saved to $resultsDir\" -ForegroundColor Green
Write-Host "   - Standard_Benchmark_Results.csv" -ForegroundColor Green
Write-Host "   - Parameter_D_Results.csv" -ForegroundColor Green
Write-Host "==========================================" -ForegroundColor Green
