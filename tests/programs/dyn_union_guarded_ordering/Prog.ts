function small(v: any): string {
    if (typeof v === "number" && v < 10) {
        return "small " + v;
    }
    if (typeof v === "string" && v.length < 3) {
        return "short " + v;
    }
    return "other";
}

export function run(): void {
    let v: any = 4;
    console.log(small(v));
    v = 40;
    console.log(small(v));
    v = "ab";
    console.log(small(v));
    v = "abcdef";
    console.log(small(v));
}
