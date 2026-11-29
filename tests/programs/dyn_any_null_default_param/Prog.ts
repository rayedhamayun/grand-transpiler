function scaled(x: any, factor: any): number {
    if (x === null) {
        x = 10;
    }
    if (factor === null) {
        factor = 2;
    }
    return x * factor;
}

export function run(): void {
    console.log(scaled(3, 3));
    console.log(scaled(null, 3));
    console.log(scaled(4, null));
    console.log(scaled(null, null));
}
