class Rng {
    seed: number;

    constructor(seed: number) {
        this.seed = seed;
    }

    next(): number {
        this.seed = (this.seed * 75 + 74) % 65537;
        return this.seed;
    }

    below(n: number): number {
        return this.next() % n;
    }
}

class Customer {
    id: number;
    arrival: number;
    work: number;
    next: Customer | null = null;

    constructor(id: number, arrival: number, work: number) {
        this.id = id;
        this.arrival = arrival;
        this.work = work;
    }
}

class Teller {
    name: string;
    busyUntil = 0;
    served = 0;
    worked = 0;

    constructor(name: string) {
        this.name = name;
    }
}

class Line {
    head: Customer | null = null;
    tail: Customer | null = null;
    length = 0;
    longest = 0;

    join(c: Customer): void {
        if (this.tail === null) {
            this.head = c;
        } else {
            this.tail.next = c;
        }
        this.tail = c;
        this.length++;
        if (this.length > this.longest) {
            this.longest = this.length;
        }
    }

    leave(): Customer | null {
        const c = this.head;
        if (c !== null) {
            this.head = c.next;
            if (this.head === null) {
                this.tail = null;
            }
            this.length--;
        }
        return c;
    }
}

export function run(): void {
    const rng = new Rng(2024);
    const line = new Line();
    const a = new Teller("A");
    const b = new Teller("B");
    let ids = 0;
    let totalWait = 0;
    let maxWait = 0;
    let served = 0;
    for (let tick = 1; tick <= 40; tick++) {
        if (rng.below(10) < 6) {
            ids++;
            line.join(new Customer(ids, tick, 1 + rng.below(5)));
        }
        let t = 0;
        while (t < 2) {
            const teller = t === 0 ? a : b;
            if (teller.busyUntil <= tick && line.length > 0) {
                const c = line.leave()!;
                const wait = tick - c.arrival;
                totalWait += wait;
                if (wait > maxWait) {
                    maxWait = wait;
                }
                teller.busyUntil = tick + c.work;
                teller.served++;
                teller.worked += c.work;
                served++;
            }
            t++;
        }
        if (tick % 10 === 0) {
            console.log("tick " + tick + ": " + ids + " arrived, " + served + " served, " + line.length + " waiting");
        }
    }
    console.log("A served " + a.served + " (" + a.worked + " ticks), B served " + b.served + " (" + b.worked + " ticks)");
    console.log("average wait " + (served === 0 ? 0 : Math.trunc(totalWait / served)) + ", longest wait " + maxWait + ", longest line " + line.longest);
}
