function show(a: number, b: number): string {
    return a + "/" + b + "=" + Math.trunc(a / b) + " r" + a % b;
}

export function run(): void {
    console.log(show(17, 5) + "  " + show(-17, 5));
    console.log(show(17, -5) + "  " + show(-17, -5));
    console.log(show(4, 7) + "  " + show(-4, 7) + "  " + show(0, 3));
    let x = 1000;
    x = Math.trunc(x / 7);
    x %= 13;
    x *= -9;
    x = Math.trunc(x / 4);
    console.log(x);
    let digits = 0;
    let n = -98765;
    while (n !== 0) {
        n = Math.trunc(n / 10);
        digits++;
    }
    console.log(digits + " digits");
    console.log(Math.trunc(-7 / 2) * 2 + -7 % 2);
}
