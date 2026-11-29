function same(a: any, b: any): string {
    return a === b ? "same" : "different";
}

export function run(): void {
    console.log(same(1, 1));
    console.log(same("x", "x"));
    console.log(same(1, 2));
    console.log(same("x", "y"));
}
