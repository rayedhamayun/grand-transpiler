function percent(part: number, whole: number): number {
    return Math.trunc(part * 100 / whole);
}

export function ratio(done: any, total: any): number {
    return percent(done, total);
}

export function scaled(x: any): any {
    return x * 4 - 1;
}

export function run(): void {
    console.log(percent(1, 4));
}
