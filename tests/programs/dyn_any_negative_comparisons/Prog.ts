function band(v: any): string {
    if (v < -3) {
        return "very low";
    }
    if (-v > 0) {
        return "low";
    }
    if (v <= 0) {
        return "zero";
    }
    return v >= 10 ? "high" : "mid";
}

export function run(): void {
    let v: any = -8;
    while (v <= 12) {
        console.log(v + " " + band(v));
        v = v + 4;
    }
    const w: any = -(-5);
    console.log(band(w) + " " + band(-w));
}
