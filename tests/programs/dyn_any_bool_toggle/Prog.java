public class Prog {
    public static void run() {
        Object on = false;
        int flips = 0;
        for (int i = 0; i < 5; i++) {
            on = !(Boolean) on;
            if ((Boolean) on) {
                flips++;
            }
        }
        System.out.println(flips + ((Boolean) on ? " on" : " off"));
        Object both = (Boolean) on && flips > 2;
        System.out.println((Boolean) both ? "both" : "not both");
    }
}
