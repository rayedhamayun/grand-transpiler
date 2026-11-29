function kind(v: any): string {
    return typeof v === "number" ? "number " + (v - 1)
        : typeof v === "string" ? "string " + v
        : "bool";
}

export function run(): void {
    console.log(kind(10));
    console.log(kind("ten"));
    console.log(kind(true));
}
