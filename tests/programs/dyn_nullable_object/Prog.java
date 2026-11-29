class Counter {
    int count = 0;
    int step;

    Counter(int step) {
        this.step = step;
    }

    int tick() {
        count += step;
        return count;
    }
}

public class Prog {
    static Counter current = null;

    static int tickCurrent() {
        if (current == null) {
            current = new Counter(5);
        }
        return current.tick();
    }

    public static void run() {
        System.out.println(tickCurrent());
        System.out.println(tickCurrent());
        current = null;
        System.out.println(tickCurrent());
    }
}
