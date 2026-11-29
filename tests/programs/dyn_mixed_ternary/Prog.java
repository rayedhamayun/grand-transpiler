public class Prog {
    public static void run() {
        for (int i = 0; i < 3; i++) {
            String v = i == 1 ? "one" : "" + i * 10;
            System.out.println("value " + v);
        }
    }
}
