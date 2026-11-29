function weight(value: any): number {
    if (!value) {
        return 0;
    }
    if (value === true) {
        return 1;
    }
    return 2;
}

export function run(): void {
    let v: any = true;
    console.log(weight(v));
    v = 0;
    console.log(weight(v));
    v = "text";
    console.log(weight(v));
    v = 5;
    console.log(weight(v) + " " + v);
}
