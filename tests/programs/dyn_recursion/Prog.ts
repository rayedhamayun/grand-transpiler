function factorial(n: any): any {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

function repeat(text: any, times: any): any {
    if (times == 0) {
        return "";
    }
    return text + repeat(text, times - 1);
}

export function run(): void {
    console.log(factorial(6));
    console.log(repeat("ab", 3));
}
