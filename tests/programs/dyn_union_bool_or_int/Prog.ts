function score(v: any): number {
    if (typeof v === "boolean") {
        return v ? 100 : -100;
    }
    return v * 10;
}

export function run(): void {
    let v: any = true;
    let total = score(v);
    v = 3;
    total += score(v);
    v = false;
    total += score(v);
    v = -1;
    total += score(v);
    console.log(total);
    console.log(score(7) + " " + score(true));
}
