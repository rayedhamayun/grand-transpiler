function isEven(n: any): any {
    return n == 0 ? true : isOdd(n - 1);
}

function isOdd(n: any): any {
    return n == 0 ? false : isEven(n - 1);
}

export function run(): void {
    for (let i = 0; i < 5; i++) {
        console.log(i + (isEven(i) ? " even" : " odd"));
    }
}
