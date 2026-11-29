function pick(n: number): any {
    if (n == 0) {
        return null;
    }
    if (n == 1) {
        return "one";
    }
    return n;
}

export function run(): void {
    for (let i = 0; i < 3; i++) {
        const v = pick(i);
        if (v === null) {
            console.log("none");
        } else {
            console.log("got " + v);
        }
    }
}
