# DroneScript lexical analyzer (Compiler Design, CO1)

Requirements: flex, gcc, python3 (Linux, or WSL / MSYS2 on Windows).

```sh
flex dronescript.l    && gcc -O2 -I. lex.yy.c -o dscan        # original
./dscan -s sample.ds
python3 run_tests.py ./dscan

flex -Cf dronescript_v2.l && gcc -O2 -I. lex.yy.c -o dscan2   # final (Task 12)
./dscan2 feed.ds
python3 run_tests.py ./dscan2 --feed

gcc -O2 handscan.c -o hscan                                   # comparison only

mkdir -p out/data
for n in 100 1000 10000 100000; do
  python3 gen.py mission $n out/data/m$n.ds
  python3 gen.py feed    $n out/data/f$n.ds
done
./dscan -q out/data/m100000.ds
```

For the design comparison, build dscan, dscan2 (default tables), dscan2_full (-Cf),
dscan2_fast (-CF) and hscan into out/, then run: python3 bench.py out
