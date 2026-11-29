function find(target: number, limit: number): any {
    for (let i = 0; i < limit; i++) {
        if (i * i == target) {
            return i;
        }
    }
    return null;
}

function report(target: number): void {
    const root: any = find(target, 20);
    if (root === null) {
        console.log(target + " is not a square");
    } else {
        console.log(target + " is " + root + " squared");
    }
}

export function run(): void {
    report(49);
    report(50);
    report(0);
}
