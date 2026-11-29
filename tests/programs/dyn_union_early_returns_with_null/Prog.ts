function cost(v: any): number {
    if (v === null) {
        return 0;
    }
    if (typeof v === "string") {
        return v.length * 10;
    }
    return v * 100;
}

export function run(): void {
    let total = 0;
    let v: any = null;
    total += cost(v);
    v = "abc";
    total += cost(v);
    v = 2;
    total += cost(v);
    console.log(total);
    console.log(cost(null) + cost("") + cost(1));
}
