public class Prog {
    public static void run() {
        for (int i = 0; i < 4; i++) {
            String size = i < 2 ? "small" : "large";
            int score = i % 2 == 0 ? i * 10 : i;
            System.out.println(size + " " + score);
        }
    }
}
