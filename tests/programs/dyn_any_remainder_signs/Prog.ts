function parity(v: any): string {
    return v % 2 === 0 ? "even" : "odd";
}

export function run(): void {
    const values: any = -7;
    let v: any = values;
    let line = "";
    while (v < 8) {
        line = line + v + ":" + (v % 3) + ":" + parity(v) + " ";
        v = v + 3;
    }
    console.log(line);
    const big: any = 100;
    console.log(big % 7 + " " + (-big % 7) + " " + (big % -7));
}
