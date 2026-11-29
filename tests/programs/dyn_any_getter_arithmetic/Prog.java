class Meter {
    private Object reading;

    Meter(Object start) {
        reading = start;
    }

    Object value() {
        return reading;
    }

    Meter advance(Object by) {
        reading = (Integer) reading + (Integer) by;
        return this;
    }
}

public class Prog {
    public static void run() {
        Meter m = new Meter(100);
        System.out.println((Integer) m.value() + 1);
        m.advance(5).advance(-2);
        System.out.println((Integer) m.value() * 2);
        Meter n = new Meter((Integer) m.value() - 100);
        System.out.println(n.advance(m.value()).value());
    }
}
