class Countdown {
    int left;

    Countdown(int left) {
        this.left = left;
    }

    Object next() {
        if (left == 0) {
            return "liftoff";
        }
        return new Countdown(left - 1);
    }
}

public class Prog {
    public static void run() {
        Object cur = new Countdown(3);
        while (cur instanceof Countdown) {
            System.out.println("t-" + ((Countdown) cur).left);
            cur = ((Countdown) cur).next();
        }
        System.out.println(cur);
    }
}
