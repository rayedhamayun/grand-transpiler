function same(a: any, b: any): string {
    return a === b ? "same" : "differ";
}

export function run(): void {
    let a: any = 1;
    let b: any = 1;
    console.log(same(a, b));
    b = "1";
    console.log(same(a, b));
    a = "1";
    console.log(same(a, b));
    a = 2;
    b = 3;
    console.log(same(a, b) + " " + same(a + 1, b));
}
