class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

public class Prog {
    static Object advance(Object v) {
        if (v instanceof Integer) {
            v = (Integer) v + 5;
            return v;
        }
        ((Counter) v).tick();
        return v;
    }

    public static void run() {
        Object n = advance(10);
        System.out.println(n instanceof Integer ? "number " + n : "other");
        Object c = advance(new Counter());
        System.out.println(c instanceof Counter ? "counter " + ((Counter) c).count : "other");
    }
}
