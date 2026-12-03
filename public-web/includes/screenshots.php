<?php
$groups = [
    'Conversations and writing' => [
        ['writing-message','Write a message','A multiline draft beneath a conversation with a selected code message','Draft a longer reply while keeping the conversation and formatting toolbar in view.'],
        ['attachments','Preview and save attachments','Image preview and a file card with type, size and icon-labelled Open and Save buttons','Preview images against the conversation background; files use compact cards and attachment controls wrap to fit the pane.'],
    ],
    'Find the right context' => [
        ['search-results','Find a message','Conversation search showing two matching results and a text preview','Search within a conversation, read the highlighted match and cycle through occurrences with Next match.'],
        ['search-context','Read around a search result','Search context view marking the matching message among surrounding conversation','View surrounding messages, then return to the same results with Back to results.'],
        ['thread-actions','Reply in a thread','Message and thread window showing replies, a draft response and reaction controls','Read replies and prepare a response; quote, reaction and own-message editing controls stay together.'],
    ],
    'Explore your workspace' => [
        ['members-sidebar','See who is around','Channel members sidebar with online filtering and user details','Browse members, filter online users and open individual profiles.'],
        ['author-profile','Open a member profile','Member profile with an avatar header and full-width detail fields','Read profile details beneath the avatar, with room for names, status and contact information.'],
        ['profile-narrow','Keep profiles readable in a smaller window','Narrow AmigaOS window with wrapped member profile fields','Profile fields wrap within the sidebar while the conversation remains visible.'],
        ['emoji-picker','Choose an emoji','Native emoji picker with category browsing, search and a workspace custom switch','Browse standard emoji or switch to the custom collection supplied by your Rocket.Chat server.'],
    ],
    'Themes and appearance' => [
        ['accessible-toolbar','Make controls easier to see','Classic Blue interface with larger toolbar icons and an orange keyboard focus outline','Choose larger icons, a strong focus outline and Text plus/minus controls in Appearance.'],
        ['theme-editor','Make a theme your own','Integrated theme editor with palette and theme package controls','Adjust colours, save a new theme, and import or export theme packages.'],
        ['theme-classic-blue','Classic Amiga blue','AmiRocket using its Classic Blue AmigaOS-inspired palette','Use the blue, white and orange palette inspired by early AmigaOS preferences.'],
    ],
    'Manage your client' => [
        ['transfers','Watch a download','Transfer manager displaying example download progress and cancellation controls','Monitor transfers, cancel a job and inspect its destination or retry options.'],
        ['saved-conversations','Revisit saved conversations','Two saved text snapshots with cache size and expiry controls','Open a read-only snapshot, remove one entry or adjust automatic expiry.'],
        ['notifications','Set your notification preferences','Notification controls with automatic AmiNotis detection and message-preview privacy','Use a running AmiNotis service or the local fallback, and choose whether message text is included.'],
        ['preferences','Adjust the client','General preferences with preview, cache and performance settings','Tune previews, resources and appearance; Use applies settings for the session and Save keeps them.'],
        ['plugins','Manage extensions','Plugin preferences with activation and configuration controls','Inspect installed plugins and choose which extensions are active.'],
    ],
];
function usage_screenshot_figures($shots) {
    foreach ($shots as [$file,$caption,$alt,$description]) {
        $url=site_asset('assets/screenshots/'.$file.'.png'); ?>
<figure><a href="<?= site_escape($url) ?>" target="_blank" rel="noopener"><img src="<?= site_escape($url) ?>" alt="<?= site_escape($alt) ?>" loading="lazy"></a><figcaption><strong><?= site_escape($caption) ?></strong><span><?= site_escape($description) ?></span></figcaption></figure>
<?php }
} ?>
<section id="screenshots" class="native-gallery wrap" aria-labelledby="usage-title">
<div class="section-kicker">MORE FROM THE WORKBENCH</div>
<h2 id="usage-title">AmiRocket in use.</h2>
<p>Write messages, preview attachments and explore the client. Select an image to see it full size.</p>
<div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Conversations and writing']); ?></div>
<details class="screenshot-extra"><summary>Search and threads <span>3 screenshots</span></summary><div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Find the right context']); ?></div></details>
<details class="screenshot-extra"><summary>Members, profiles and workspace emoji <span>4 screenshots</span></summary><div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Explore your workspace']); ?></div></details>
<details class="screenshot-extra"><summary>Themes and appearance <span>3 screenshots</span></summary><div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Themes and appearance']); ?></div></details>
<details class="screenshot-extra"><summary>Transfers, saved conversations and settings <span>5 screenshots</span></summary><div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Manage your client']); ?></div></details>
<p class="screenshot-note">Interface examples may include development features; availability depends on your installed release.</p>
<p class="screenshot-note">Captured from the native AmiRocket interface running on AmigaOS 3.2.3.</p>
</section>
