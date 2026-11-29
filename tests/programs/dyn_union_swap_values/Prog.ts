function show(v: any): string {
    return typeof v === "number" ? "n" + v : "s" + v;
}

export function run(): void {
    let a: any = 1;
    let b: any = "one";
    console.log(show(a) + " " + show(b));
    let t: any = a;
    a = b;
    b = t;
    console.log(show(a) + " " + show(b));
    t = a;
    a = b;
    b = t;
    console.log(show(a) + " " + show(b));
}
