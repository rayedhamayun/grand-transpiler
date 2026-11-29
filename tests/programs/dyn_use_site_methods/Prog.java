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
    public static String report(Counter counter) {
        return "at " + counter.count + " stepping " + counter.step;
    }

    public static void run() {
        System.out.println("report is only called by other code");
    }
}
