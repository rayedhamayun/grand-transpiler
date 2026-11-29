function gcd(a: number, b: number): number {
    return b === 0 ? a : gcd(b, a % b);
}

function lcm(a: number, b: number): number {
    return Math.trunc(a / gcd(a, b)) * b;
}

function digitSum(n: number): number {
    let sum = 0;
    while (n > 0) {
        sum += n % 10;
        n = Math.trunc(n / 10);
    }
    return sum;
}

function isPerfect(n: number): boolean {
    let sum = 0;
    for (let d = 1; d < n; d++) {
        if (n % d === 0) {
            sum += d;
        }
    }
    return sum === n;
}

function toBase(n: number, base: number): string {
    if (n < base) {
        return "" + n;
    }
    return toBase(Math.trunc(n / base), base) + (n % base);
}

export function run(): void {
    console.log(gcd(84, 36) + " " + gcd(17, 5) + " " + lcm(4, 6) + " " + lcm(21, 6));
    console.log(digitSum(98765) + " " + digitSum(0) + " " + digitSum(1001));
    let perfect = "";
    for (let n = 2; n < 500; n++) {
        if (isPerfect(n)) {
            perfect = perfect + n + " ";
        }
    }
    console.log(perfect);
    console.log(toBase(10, 2) + " " + toBase(255, 8) + " " + toBase(100, 3));
}
