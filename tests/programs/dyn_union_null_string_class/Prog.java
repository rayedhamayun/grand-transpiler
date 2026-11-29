class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

public class Prog {
    static Object state = null;

    static String report() {
        if (state == null) {
            return "unset";
        }
        if (state instanceof Counter) {
            return "count " + ((Counter) state).tick();
        }
        return "label " + state;
    }

    public static void run() {
        System.out.println(report());
        state = "ready";
        System.out.println(report());
        state = new Counter();
        System.out.println(report());
        System.out.println(report());
    }
}
