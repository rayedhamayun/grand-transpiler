class Term {
    coef: number;
    exp: number;
    next: Term | null;

    constructor(coef: number, exp: number, next: Term | null) {
        this.coef = coef;
        this.exp = exp;
        this.next = next;
    }
}

class Poly {
    head: Term | null = null;

    add(coef: number, exp: number): Poly {
        if (coef === 0) {
            return this;
        }
        if (this.head === null || this.head.exp < exp) {
            this.head = new Term(coef, exp, this.head);
            return this;
        }
        let at = this.head;
        while (at.next !== null && at.next.exp >= exp) {
            at = at.next;
        }
        if (at.exp === exp) {
            at.coef += coef;
            this.dropZeros();
            return this;
        }
        at.next = new Term(coef, exp, at.next);
        return this;
    }

    dropZeros(): void {
        while (this.head !== null && this.head.coef === 0) {
            this.head = this.head.next;
        }
        let at = this.head;
        while (at !== null && at.next !== null) {
            if (at.next.coef === 0) {
                at.next = at.next.next;
            } else {
                at = at.next;
            }
        }
    }

    plus(o: Poly): Poly {
        const out = new Poly();
        let t = this.head;
        while (t !== null) {
            out.add(t.coef, t.exp);
            t = t.next;
        }
        t = o.head;
        while (t !== null) {
            out.add(t.coef, t.exp);
            t = t.next;
        }
        return out;
    }

    times(o: Poly): Poly {
        const out = new Poly();
        let a = this.head;
        while (a !== null) {
            let b = o.head;
            while (b !== null) {
                out.add(a.coef * b.coef, a.exp + b.exp);
                b = b.next;
            }
            a = a.next;
        }
        return out;
    }

    derivative(): Poly {
        const out = new Poly();
        let t = this.head;
        while (t !== null) {
            if (t.exp > 0) {
                out.add(t.coef * t.exp, t.exp - 1);
            }
            t = t.next;
        }
        return out;
    }

    at(x: number): number {
        let sum = 0;
        let t = this.head;
        while (t !== null) {
            let power = 1;
            for (let i = 0; i < t.exp; i++) {
                power *= x;
            }
            sum += t.coef * power;
            t = t.next;
        }
        return sum;
    }

    degree(): number {
        return this.head === null ? -1 : this.head.exp;
    }

    text(): string {
        if (this.head === null) {
            return "0";
        }
        let out = "";
        let t: Term | null = this.head;
        while (t !== null) {
            const c = t.coef;
            const size = c < 0 ? -c : c;
            if (out === "") {
                out = c < 0 ? "-" : "";
            } else {
                out = out + (c < 0 ? " - " : " + ");
            }
            if (size !== 1 || t.exp === 0) {
                out = out + size;
            }
            if (t.exp > 0) {
                out = out + "x" + (t.exp > 1 ? "^" + t.exp : "");
            }
            t = t.next;
        }
        return out;
    }
}

export function run(): void {
    const p = new Poly().add(3, 2).add(-1, 1).add(5, 0);
    const q = new Poly().add(1, 1).add(-2, 0);
    console.log("p = " + p.text() + ", q = " + q.text());
    console.log("p + q = " + p.plus(q).text());
    console.log("p * q = " + p.times(q).text() + " (degree " + p.times(q).degree() + ")");
    console.log("p' = " + p.derivative().text() + ", p'' = " + p.derivative().derivative().text() + ", p''' = " + p.derivative().derivative().derivative().text());
    let values = "";
    for (let x = -2; x <= 2; x++) {
        values = values + p.at(x) + " ";
    }
    console.log("p(-2..2) = " + values);
    const cancel = new Poly().add(1, 3).add(2, 1).plus(new Poly().add(-1, 3).add(-2, 1).add(7, 0));
    console.log("cancel = " + cancel.text() + " (degree " + cancel.degree() + ")");
    const square = q.times(q).times(q);
    console.log("q^3 = " + square.text() + " at 3 = " + square.at(3));
}
