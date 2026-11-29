export function run(): void {
    let n: any = 27;
    let steps: any = 0;
    while (n != 1) {
        if (n % 2 == 0) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        steps++;
    }
    console.log(steps);
}
