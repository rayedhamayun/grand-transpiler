function gcd(a: number, b: number): number {
    if (a < 0) {
        a = -a;
    }
    if (b < 0) {
        b = -b;
    }
    while (b !== 0) {
        const t = a % b;
        a = b;
        b = t;
    }
    return a;
}

class Fraction {
    num: number;
    den: number;

    constructor(num: number, den: number) {
        if (den < 0) {
            num = -num;
            den = -den;
        }
        const g = gcd(num, den);
        this.num = g === 0 ? 0 : Math.trunc(num / g);
        this.den = g === 0 ? 1 : Math.trunc(den / g);
    }

    plus(o: Fraction): Fraction {
        return new Fraction(this.num * o.den + o.num * this.den, this.den * o.den);
    }

    minus(o: Fraction): Fraction {
        return new Fraction(this.num * o.den - o.num * this.den, this.den * o.den);
    }

    times(o: Fraction): Fraction {
        return new Fraction(this.num * o.num, this.den * o.den);
    }

    over(o: Fraction): Fraction {
        return new Fraction(this.num * o.den, this.den * o.num);
    }

    compare(o: Fraction): number {
        const left = this.num * o.den;
        const right = o.num * this.den;
        return left < right ? -1 : left > right ? 1 : 0;
    }

    text(): string {
        return this.den === 1 ? "" + this.num : this.num + "/" + this.den;
    }
}

function harmonic(n: number): Fraction {
    let sum = new Fraction(0, 1);
    for (let k = 1; k <= n; k++) {
        sum = sum.plus(new Fraction(1, k));
    }
    return sum;
}

function continued(f: Fraction): string {
    let num = f.num;
    let den = f.den;
    let out = "[";
    let first = true;
    while (den !== 0) {
        const whole = Math.trunc(num / den);
        out = out + whole;
        if (first) {
            out = out + ";";
        }
        first = false;
        const rest = num - whole * den;
        num = den;
        den = rest;
        if (den !== 0) {
            out = out + " ";
        }
    }
    return out + "]";
}

function largest(a: Fraction, b: Fraction, c: Fraction): Fraction {
    let best = a;
    if (b.compare(best) > 0) {
        best = b;
    }
    if (c.compare(best) > 0) {
        best = c;
    }
    return best;
}

export function run(): void {
    const half = new Fraction(1, 2);
    const third = new Fraction(2, -6);
    console.log(half.text() + " " + third.text() + " " + new Fraction(10, 4).text() + " " + new Fraction(0, 7).text());
    console.log(half.plus(third).text() + " " + half.minus(third).text() + " " + half.times(third).text() + " " + half.over(third).text());
    let h = "";
    for (let n = 1; n <= 6; n++) {
        h = h + harmonic(n).text() + " ";
    }
    console.log(h);
    console.log(continued(new Fraction(415, 93)) + " " + continued(new Fraction(7, 1)) + " " + continued(new Fraction(13, 8)));
    const big = largest(new Fraction(3, 7), new Fraction(5, 12), new Fraction(4, 9));
    console.log(big.text() + " " + half.compare(new Fraction(3, 6)) + " " + third.compare(half));
}
