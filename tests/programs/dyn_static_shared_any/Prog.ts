class Ticket {
    static issued: any = 0;
    id: number;

    constructor() {
        Ticket.issued = Ticket.issued + 1;
        this.id = Ticket.issued;
    }
}

export function run(): void {
    const a = new Ticket();
    const b = new Ticket();
    const c = new Ticket();
    console.log(a.id + " " + b.id + " " + c.id);
    console.log(Ticket.issued);
}
