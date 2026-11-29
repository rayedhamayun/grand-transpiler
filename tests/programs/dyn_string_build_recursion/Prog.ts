function countdown(n: any, acc: any): any {
    if (n == 0) {
        return acc + "go";
    }
    return countdown(n - 1, acc + n + " ");
}

export function run(): void {
    console.log(countdown(3, ""));
    console.log(countdown(1, ">"));
}
