function collatz(n: any, steps: any): any {
    if (n === 1) {
        return steps;
    }
    if (steps > 15) {
        return "long";
    }
    return collatz(n % 2 === 0 ? n / 2 : 3 * n + 1, steps + 1);
}

function report(v: any): string {
    return typeof v === "number" ? "steps " + v : "gave up (" + v + ")";
}

export function run(): void {
    console.log(report(collatz(6, 0)));
    console.log(report(collatz(27, 0)));
    console.log(report(collatz(1, 0)));
    console.log(report(collatz(16, 0)));
}
