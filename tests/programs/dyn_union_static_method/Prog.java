class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

class Describer {
    static String of(Object v) {
        if (v instanceof Counter) {
            return "counter at " + ((Counter) v).count;
        }
        return "value " + v;
    }
}

public class Prog {
    public static void run() {
        Counter c = new Counter();
        c.tick();
        System.out.println(Describer.of(c));
        System.out.println(Describer.of("x"));
        System.out.println(Describer.of(5));
    }
}
