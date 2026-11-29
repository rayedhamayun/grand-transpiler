function max2(a: any, b: any): any {
    return a > b ? a : b;
}

function max3(a: any, b: any, c: any): any {
    return max2(max2(a, b), c);
}

export function run(): void {
    console.log(max3(1, 2, 3));
    console.log(max3(9, -2, 3));
    console.log(max3(-5, -5, -9));
    const m = max3(4, 8, 8);
    console.log(m * m);
}
