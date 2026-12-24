# run_all.ps1 - Windows PowerShell. Runs every (structure, N) combination 3 times.
# Build first:  g++ -std=c++17 -O2 -o benchmark.exe benchmarks/benchmark.cpp -lpsapi
$exe  = ".\benchmark.exe"
$data = "data\variants_100k.csv"
$out  = "benchmarks\results\results.csv"
$reps = 3
if (-not (Test-Path $exe))  { Write-Host "build benchmark.exe first (see header of this script)"; exit 1 }
if (-not (Test-Path $data)) { Write-Host "missing $data  - run: .\gen.exe 100000 42 data\variants_100k.csv"; exit 1 }
New-Item -ItemType Directory -Force "benchmarks\results" | Out-Null
& $exe --header-only | Out-File -Encoding ascii $out
foreach ($rep in 1..$reps) {
  foreach ($n in 10000, 25000, 50000, 100000) {
    foreach ($s in "list", "avl", "hash") {
      Write-Host "rep $rep  N=$n  $s"
      & $exe $s $n $data 42 | Out-File -Append -Encoding ascii $out
    }
  }
}
Write-Host "done -> $out"
