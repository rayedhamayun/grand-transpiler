export function run(): void {
    let n: any = 5;
    let acc: any = "";
    do {
        acc = acc + n;
        n = n - 1;
    } while (n > 0);
    console.log(acc);
    let steps: any = 0;
    do {
        steps += 10;
    } while (steps < 5);
    console.log(steps + n);
}
