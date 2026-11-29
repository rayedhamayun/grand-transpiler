function check(v: any): string {
    let out = "";
    out = out + (v === "3" ? "S" : "-");
    out = out + (v === 3 ? "N" : "-");
    out = out + (v !== "x" ? "!x" : "x");
    return out;
}

export function run(): void {
    let v: any = 3;
    console.log(check(v));
    v = "3";
    console.log(check(v));
    v = "x";
    console.log(check(v));
    v = 4;
    console.log(check(v));
}
