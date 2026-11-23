class Ticket {
    private static issued = 0;
    static readonly LIMIT = 3;
    private readonly number: number;
    private holder: string;

    private constructor(holder: string) {
        Ticket.issued++;
        this.number = Ticket.issued;
        this.holder = holder;
    }

    static issue(holder: string): Ticket | null {
        return Ticket.issued < Ticket.LIMIT ? new Ticket(holder) : null;
    }

    static remaining(): number {
        return Ticket.LIMIT - Ticket.issued;
    }

    describe(): string {
        return this.holder + " #" + this.number + (this.number === Ticket.LIMIT ? " (last)" : "");
    }
}

class Geometry {
    static square(x: number): number {
        return x * x;
    }

    static distance2(x1: number, y1: number, x2: number, y2: number): number {
        return Geometry.square(x2 - x1) + Geometry.square(y2 - y1);
    }
}

class Tally {
    private total: number;
    count = 0;

    constructor(start: number) {
        this.total = start;
    }

    add(amount: number): void {
        this.total += amount;
        this.count++;
    }

    getTotal(): number {
        return this.total;
    }
}

let runs = 0;

export function run(): void {
    runs++;
    const a = Ticket.issue("ann");
    const b = Ticket.issue("bob");
    const c = Ticket.issue("cy");
    const d = Ticket.issue("dee");
    console.log(a!.describe());
    console.log(b!.describe());
    console.log(c!.describe());
    console.log(d === null ? "sold out" : d.describe());
    console.log(Ticket.remaining());
    console.log(Geometry.distance2(1, 2, 4, 6));
    const p = new Tally(5);
    p.add(Geometry.square(3));
    console.log(p.getTotal() + " " + runs + " " + p.count);
}
