function describe(value: any): string {
    if (value === null) {
        return "nothing";
    }
    return "got " + value;
}

export function run(): void {
    let slot: any = null;
    console.log(describe(slot));
    slot = 12;
    console.log(describe(slot));
    slot = "twelve";
    console.log(describe(slot));
    slot = null;
    console.log(describe(slot));
}
