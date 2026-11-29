class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

public class Prog {
    static String state(Object v, Object other) {
        if (v == null) {
            return "missing";
        }
        return v.equals(other) ? "matches" : "differs";
    }

    public static void run() {
        Counter a = new Counter();
        Counter b = new Counter();
        System.out.println(state(null, a));
        System.out.println(state(a, a));
        System.out.println(state(a, b));
    }
}
