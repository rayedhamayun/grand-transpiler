class Ticket {
    static int nextId = 1;
    static int issued = 0;
    int id;
    String kind;

    private Ticket(String kind) {
        id = Ticket.nextId;
        Ticket.nextId += kind.equals("vip") ? 10 : 1;
        Ticket.issued++;
        this.kind = kind;
    }

    static Ticket regular() {
        return new Ticket("regular");
    }

    static Ticket vip() {
        return new Ticket("vip");
    }

    String label() {
        return kind + "#" + id;
    }
}

class Counter {
    static int total = 0;
    int count = 0;

    Counter hit() {
        count++;
        Counter.total++;
        return this;
    }
}

public class Prog {
    public static void run() {
        Ticket a = Ticket.regular();
        Ticket b = Ticket.vip();
        Ticket c = Ticket.regular();
        System.out.println(a.label() + " " + b.label() + " " + c.label() + " issued " + Ticket.issued);
        Counter x = new Counter().hit().hit();
        Counter y = new Counter().hit();
        y.hit().hit();
        System.out.println(x.count + " " + y.count + " " + Counter.total);
        Counter.total = 100;
        x.hit();
        System.out.println(Counter.total + " " + Ticket.nextId);
    }
}
