function isEven(n: number): boolean {
    return n === 0 ? true : isOdd(n - 1);
}

function isOdd(n: number): boolean {
    return n === 0 ? false : isEven(n - 1);
}

function female(n: number): number {
    return n === 0 ? 1 : n - male(female(n - 1));
}

function male(n: number): number {
    return n === 0 ? 0 : n - female(male(n - 1));
}

function ackermann(m: number, n: number): number {
    if (m === 0) {
        return n + 1;
    }
    if (n === 0) {
        return ackermann(m - 1, 1);
    }
    return ackermann(m - 1, ackermann(m, n - 1));
}

export function run(): void {
    let parity = "";
    for (let i = 0; i < 7; i++) {
        parity = parity + (isEven(i) ? "e" : "o");
    }
    console.log(parity);
    let f = "";
    let m = "";
    for (let i = 0; i < 10; i++) {
        f = f + female(i) + " ";
        m = m + male(i) + " ";
    }
    console.log(f);
    console.log(m);
    console.log(ackermann(2, 3) + " " + ackermann(1, 5) + " " + ackermann(3, 2));
}
