function square(n: any): any {
    return n * n;
}

function addAll(a: any, b: any, c: any): any {
    return a + b + c;
}

export function run(): void {
    console.log(square(7));
    console.log(addAll(1, 2, 3));
    console.log(square(addAll(1, 1, 1)));
}
