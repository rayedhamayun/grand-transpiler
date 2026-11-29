function half(n: number): number {
    return Math.trunc(n / 2);
}

export function run(): void {
    let v: any = "start";
    console.log(v);
    v = 30;
    const n: number = v;
    console.log(half(n));
    console.log(half(v));
}
