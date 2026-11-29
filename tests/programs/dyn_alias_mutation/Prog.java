class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

public class Prog {
    public static void run() {
        Object first = new Counter();
        Object second = first;
        ((Counter) first).tick();
        ((Counter) second).tick();
        System.out.println(((Counter) first).count + " " + ((Counter) second).count);
        System.out.println(first.equals(second) ? "same object" : "different objects");
    }
}
