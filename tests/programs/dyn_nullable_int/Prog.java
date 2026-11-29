public class Prog {
    static boolean hasBest = false;
    static int best = 0;

    static void offer(int score) {
        if (!hasBest || score > best) {
            best = score;
            hasBest = true;
        }
    }

    public static void run() {
        System.out.println(!hasBest ? "no best yet" : "has best");
        offer(4);
        offer(11);
        offer(7);
        System.out.println("best " + best);
        System.out.println(best * 2);
    }
}
