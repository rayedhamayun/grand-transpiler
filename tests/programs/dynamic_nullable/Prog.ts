let best: any = null;

function consider(value: number): void {
    if (best === null || value > best) {
        best = value;
    }
}

function describe(found: any): string {
    if (found === null) {
        return "nothing";
    }
    return "found " + found;
}

export function run(): void {
    console.log(describe(best));
    consider(3);
    consider(9);
    consider(4);
    console.log(describe(best));
    console.log(best + 1);

    let note: any = null;
    if (note === null) {
        console.log("no note yet");
    }
    note = "ready";
    console.log(note + "!");

    let empty: any = null;
    if (empty === null) {
        console.log("still empty");
    }
}
