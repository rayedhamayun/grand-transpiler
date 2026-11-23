class Ticket {
    private static int issued = 0;
    static final int LIMIT = 3;
    private final int number;
    private String holder;

    private Ticket(String holder) {
        issued++;
        number = issued;
        this.holder = holder;
    }

    static Ticket issue(String holder) {
        return issued < LIMIT ? new Ticket(holder) : null;
    }

    static int remaining() {
        return LIMIT - issued;
    }

    String describe() {
        return holder + " #" + number + (number == LIMIT ? " (last)" : "");
    }
}

class Geometry {
    static int square(int x) {
        return x * x;
    }

    static int distance2(int x1, int y1, int x2, int y2) {
        return square(x2 - x1) + square(y2 - y1);
    }
}

public class Prog {
    private int total;
    int count;
    static int runs = 0;

    Prog(int start) {
        total = start;
    }

    void add(int amount) {
        total += amount;
        count++;
    }

    int total() {
        return total;
    }

    public static void run() {
        runs++;
        Ticket a = Ticket.issue("ann");
        Ticket b = Ticket.issue("bob");
        Ticket c = Ticket.issue("cy");
        Ticket d = Ticket.issue("dee");
        System.out.println(a.describe());
        System.out.println(b.describe());
        System.out.println(c.describe());
        System.out.println(d == null ? "sold out" : d.describe());
        System.out.println(Ticket.remaining());
        System.out.println(Geometry.distance2(1, 2, 4, 6));
        Prog p = new Prog(5);
        p.add(Geometry.square(3));
        System.out.println(p.total() + " " + runs + " " + p.count);
    }
}
