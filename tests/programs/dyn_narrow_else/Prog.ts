function describe(v: any): string {
    if (typeof v !== "number") {
        return "not a number";
    } else {
        return "number " + (v * 2);
    }
}

export function run(): void {
    console.log(describe(21));
    console.log(describe("21"));
    console.log(describe(false));
}
