class Ticket {
    static Object issued = 0;
    int id;

    Ticket() {
        Ticket.issued = (Integer) Ticket.issued + 1;
        this.id = (Integer) Ticket.issued;
    }
}

public class Prog {
    public static void run() {
        Ticket a = new Ticket();
        Ticket b = new Ticket();
        Ticket c = new Ticket();
        System.out.println(a.id + " " + b.id + " " + c.id);
        System.out.println(Ticket.issued);
    }
}
