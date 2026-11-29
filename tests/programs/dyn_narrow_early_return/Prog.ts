function measure(v: any): string {
    if (typeof v === "string") {
        return "text " + v;
    }
    return "doubled " + (v * 2);
}

export function run(): void {
    console.log(measure("abc"));
    console.log(measure(8));
}
