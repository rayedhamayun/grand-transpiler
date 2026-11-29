function kind(v: any): string {
    if (v === null) {
        return "null";
    }
    if (v === 0) {
        return "zero";
    }
    if (v === "") {
        return "empty";
    }
    return "other " + v;
}

export function run(): void {
    let v: any = null;
    console.log(kind(v));
    v = 0;
    console.log(kind(v));
    v = "";
    console.log(kind(v));
    v = 4;
    console.log(kind(v));
    v = "x";
    console.log(kind(v));
}
