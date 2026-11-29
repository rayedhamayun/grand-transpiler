function big(v: any): string {
    return typeof v !== "number" || v > 100 ? "skip" : "keep " + v;
}

export function run(): void {
    console.log(big(7));
    console.log(big(700));
    console.log(big("x"));
}
