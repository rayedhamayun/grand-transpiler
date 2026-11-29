class Ticket {
    static nextId = 1;
    static issued = 0;
    id: number;
    kind: string;

    private constructor(kind: string) {
        this.id = Ticket.nextId;
        Ticket.nextId += kind === "vip" ? 10 : 1;
        Ticket.issued++;
        this.kind = kind;
    }

    static regular(): Ticket {
        return new Ticket("regular");
    }

    static vip(): Ticket {
        return new Ticket("vip");
    }

    label(): string {
        return this.kind + "#" + this.id;
    }
}

class Counter {
    static total = 0;
    count = 0;

    hit(): Counter {
        this.count++;
        Counter.total++;
        return this;
    }
}

export function run(): void {
    const a = Ticket.regular();
    const b = Ticket.vip();
    const c = Ticket.regular();
    console.log(a.label() + " " + b.label() + " " + c.label() + " issued " + Ticket.issued);
    const x = new Counter().hit().hit();
    const y = new Counter().hit();
    y.hit().hit();
    console.log(x.count + " " + y.count + " " + Counter.total);
    Counter.total = 100;
    x.hit();
    console.log(Counter.total + " " + Ticket.nextId);
}
