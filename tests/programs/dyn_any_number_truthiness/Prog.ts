function sign(v: any): string {
    return v ? (v > 0 ? "positive" : "negative") : "zero";
}

export function run(): void {
    console.log(sign(0));
    console.log(sign(4));
    console.log(sign(-2));
    let n: any = 3;
    let steps = 0;
    while (n) {
        n = n - 1;
        steps++;
    }
    console.log(steps + " " + n);
    const left: any = 0;
    console.log(left || 9);
}
