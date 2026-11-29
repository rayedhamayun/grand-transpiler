class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

public class Prog {
    static Object current = "idle";

    static String step() {
        if (current instanceof Counter) {
            return "ticked " + ((Counter) current).tick();
        }
        current = (String) current + "!";
        return "text " + current;
    }

    public static void run() {
        System.out.println(step());
        current = new Counter();
        System.out.println(step());
        System.out.println(step());
    }
}
